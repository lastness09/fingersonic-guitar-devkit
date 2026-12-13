// SPDX-License-Identifier: Apache-2.0
#include "UsbAudioBridge.h"
#include "UsbAudioBuffer.h"
#include "UsbAudioConfig.h"

#include <Arduino.h>
#include <esp_arduino_version.h>
#if ESP_ARDUINO_VERSION != ESP_ARDUINO_VERSION_VAL(3, 3, 11)
#error "This experiment is pinned to Arduino ESP32 Core 3.3.11. Use Arduino Boards Manager to install the pinned core."
#endif
#include <USB.h>
#include <USBAudioCard.h>
#include <atomic>
#include <esp_log.h>
#include <tusb.h>

#if !CONFIG_TINYUSB_AUDIO_ENABLED
#error "Use Arduino ESP32 Core 3.3.11 with USB Mode set to USB-OTG (TinyUSB)."
#endif

static_assert(SAMPLE_RATE == 44100 && CHANNEL_SAMPLE_BYTES == 2, "USB audio format must match the synth");
static_assert(sizeof(GuitarAudio::StereoFrame) == 4, "USB PCM frame layout changed");

namespace {
constexpr float playbackGain = 0.5f;
constexpr size_t blockFrames = DMA_BUFFER_LEN;
USBAudioCard soundCard(SAMPLE_RATE, UAC_BPS_16, UAC_SPK_STEREO, UAC_MIC_STEREO);
GuitarAudio::PlaybackBuffer playback;
GuitarAudio::FrameQueue<2048> capture;
std::atomic<bool> ready{false};
std::atomic<bool> linkActive{false};
std::atomic<bool> playbackEnabled{false};
std::atomic<bool> captureEnabled{false};
std::atomic<uint32_t> playbackEpoch{0};
std::atomic<uint32_t> captureEpoch{0};
constexpr char logTag[] = "USB_AUDIO";

bool connected() { return linkActive.load() && tud_mounted() && !tud_suspended(); }

void onPlayback(void* data, uint16_t bytes) {
  if (!ready.load() || !connected() || !playbackEnabled.load()) return;
  soundCard.applyVolume(data, bytes);
  playback.write(static_cast<const GuitarAudio::StereoFrame*>(data), bytes / sizeof(GuitarAudio::StereoFrame));
}

void onAudioEvent(void*, esp_event_base_t base, int32_t event, void* payload) {
  if (base == ARDUINO_USB_EVENTS) {
    switch (event) {
      case ARDUINO_USB_STARTED_EVENT:
      case ARDUINO_USB_RESUME_EVENT:
        linkActive.store(true);
        break;
      case ARDUINO_USB_STOPPED_EVENT:
        playbackEnabled.store(false);
        captureEnabled.store(false);
        [[fallthrough]];
      case ARDUINO_USB_SUSPEND_EVENT:
        linkActive.store(false);
        playbackEpoch.fetch_add(1);
        captureEpoch.fetch_add(1);
        break;
      default: break;
    }
    return;
  }
  if (event != ARDUINO_USB_AUDIO_CARD_INTERFACE_ENABLE_EVENT) return;
  const auto* data = static_cast<arduino_usb_audio_card_event_data_t*>(payload);
  const bool enable = data->interface_enable.enable;
  if (data->interface_enable.interface == UAC_INTERFACE_SPK) {
    playbackEnabled.store(enable);
    playbackEpoch.fetch_add(1);
  } else {
    captureEnabled.store(enable);
    captureEpoch.fetch_add(1);
  }
  ESP_LOGI(logTag, "%s stream %s", data->interface_enable.interface == UAC_INTERFACE_SPK ? "Playback" : "Record",
           enable ? "on" : "off");
}

void captureTask(void*) {
  GuitarAudio::StereoFrame pending[blockFrames];
  uint32_t seenEpoch = captureEpoch.load();
  size_t bytes = 0;
  size_t offset = 0;
  for (;;) {
    const auto epoch = captureEpoch.load();
    if (epoch != seenEpoch || !connected() || !captureEnabled.load()) {
      capture.discard();
      bytes = offset = 0;
      seenEpoch = epoch;
    } else {
      if (offset == bytes) {
        auto count = capture.available();
        if (count > blockFrames) count = blockFrames;
        for (uint32_t i = 0; i < count; ++i) pending[i] = capture.peek(i);
        capture.consume(count);
        bytes = count * sizeof(GuitarAudio::StereoFrame);
        offset = 0;
      }
      if (offset < bytes) {
        offset += soundCard.write(reinterpret_cast<const uint8_t*>(pending) + offset, bytes - offset);
      }
    }
    vTaskDelay(1);
  }
}
} // namespace

bool usbAudioBegin() {
  soundCard.onData(onPlayback);
  soundCard.onEvent(onAudioEvent);
  USB.onEvent(onAudioEvent);
  if (!soundCard.begin()) {
    ESP_LOGE(logTag, "USB audio buffers/task could not start");
    return false;
  }
  TaskHandle_t task = nullptr;
  if (xTaskCreatePinnedToCore(captureTask, "UsbRecord", 3072, nullptr, 4, &task, 1) != pdPASS) {
    soundCard.end();
    ESP_LOGE(logTag, "USB record task could not start");
    return false;
  }
  USB.VID(0xCAFE);
#if FINGERSONIC_HW_MODEL == 2
  USB.PID(0x4004);
  USB.productName("Fingersonic_Guitar_UAC_B");
#else
  USB.PID(0x4003);
  USB.productName("Fingersonic_Guitar_UAC_A");
#endif
  USB.manufacturerName("Fingersonic");
  if (!USB.begin()) {
    vTaskDelete(task);
    soundCard.end();
    ESP_LOGE(logTag, "USB device could not start");
    return false;
  }
  ready.store(true);
  ESP_LOGI(logTag, "44.1 kHz, 16-bit stereo in/out ready");
  return true;
}

void usbAudioProcess(float* left, float* right, size_t frames) {
  if (!ready.load()) return;
  // This tap precedes host playback mixing, so DAW monitoring cannot feed itself.
  if (connected() && captureEnabled.load()) {
    GuitarAudio::StereoFrame pcm[blockFrames];
    const auto count = frames < blockFrames ? frames : blockFrames;
    for (size_t i = 0; i < count; ++i) pcm[i] = {GuitarAudio::pcm16(left[i]), GuitarAudio::pcm16(right[i])};
    capture.write(pcm, count);
  }
  static uint32_t seenEpoch = 0;
  const auto epoch = playbackEpoch.load();
  if (epoch != seenEpoch || !connected() || !playbackEnabled.load()) {
    playback.reset();
    seenEpoch = epoch;
    return;
  }
  playback.mix(left, right, frames, playbackGain);
}
