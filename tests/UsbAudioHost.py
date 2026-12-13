"""Host checks for the production audio queues, clock correction and routing."""
import _ctypes
import ctypes
from pathlib import Path
import subprocess

import sys
ROOT = Path(__file__).resolve().parents[1] / 'modules/usb_audio'
OUTPUT = Path(__file__).resolve().parents[1] / '.build/usb-audio-host' / sys.argv[1]
OUTPUT.mkdir(parents=True, exist_ok=True)
STUBS = {
    'Arduino.h': '''#pragma once
#include <stdint.h>
#include <stddef.h>
using byte = uint8_t;
using TaskHandle_t = void*;
constexpr int pdPASS = 1;
inline int xTaskCreatePinnedToCore(void (*)(void*), const char*, int, void*, int, TaskHandle_t* task, int) { *task = (void*)1; return pdPASS; }
inline void vTaskDelete(void*) {}
inline void vTaskDelay(int) {}
using esp_event_base_t = const char*;
using esp_event_handler_t = void (*)(void*, esp_event_base_t, int32_t, void*);
''',
    'atomic': '''#pragma once
namespace std {
template<class T> struct atomic {
  T value;
  T load() const { return value; }
  void store(T next) { value = next; }
  T fetch_add(T add) { T old = value; value += add; return old; }
};
}
''',
    'esp_arduino_version.h': '''#define ESP_ARDUINO_VERSION_VAL(a,b,c) ((a)*10000+(b)*100+(c))
#define ESP_ARDUINO_VERSION ESP_ARDUINO_VERSION_VAL(3,3,11)
''',
    'esp_log.h': '#define ESP_LOGI(...) ((void)0)\n#define ESP_LOGE(...) ((void)0)\n',
    'USB.h': '''#pragma once
#include <Arduino.h>
inline const char ARDUINO_USB_EVENTS[] = "usb";
enum { ARDUINO_USB_STARTED_EVENT, ARDUINO_USB_STOPPED_EVENT, ARDUINO_USB_SUSPEND_EVENT, ARDUINO_USB_RESUME_EVENT };
struct USBClass {
  void onEvent(esp_event_handler_t) {}
  void VID(int) {} void PID(int) {}
  void productName(const char*) {} void manufacturerName(const char*) {}
  bool begin() { return true; }
};
inline USBClass USB;
''',
    'USBAudioCard.h': '''#pragma once
#include <Arduino.h>
#define CONFIG_TINYUSB_AUDIO_ENABLED 1
inline const char ARDUINO_USB_AUDIO_CARD_EVENTS[] = "audio";
enum { UAC_BPS_16 = 16, UAC_SPK_STEREO = 2, UAC_MIC_STEREO = 2 };
enum { UAC_INTERFACE_SPK, UAC_INTERFACE_MIC };
enum { ARDUINO_USB_AUDIO_CARD_INTERFACE_ENABLE_EVENT = 10 };
struct arduino_usb_audio_card_event_data_t { struct { int interface; bool enable; } interface_enable; };
struct USBAudioCard {
  USBAudioCard(int, int, int, int) {}
  void onData(void (*)(void*, uint16_t)) {}
  void onEvent(esp_event_handler_t) {}
  bool begin() { return true; }
  void end() {}
  void applyVolume(void*, uint16_t) {}
  uint16_t write(const void*, uint16_t bytes) { return bytes; }
};
''',
    'tusb.h': '''#pragma once
inline bool fakeMounted = true;
inline bool tud_mounted() { return fakeMounted; }
inline bool tud_suspended() { return false; }
''',
}
for name, content in STUBS.items():
    (OUTPUT / name).write_text(content, encoding='utf-8')

SCENARIO = r'''
#include "UsbAudioBridge.cpp"
extern "C" {
int _fltused = 0;
void* memset(void* destination, int value, size_t bytes) {
  auto* output = static_cast<volatile unsigned char*>(destination);
  for (size_t i = 0; i < bytes; ++i) output[i] = value;
  return destination;
}
}
using namespace GuitarAudio;
extern "C" __declspec(dllexport) int check() {
  FrameQueue<16> queue;
  StereoFrame input[32];
  for (int i = 0; i < 32; ++i) input[i] = {(int16_t)i, (int16_t)-i};
  if (queue.write(input, 32) != 16 || queue.available() != 16) return 1;
  if (queue.peek(15).left != 15 || queue.peek(15).right != -15) return 2;
  queue.consume(8);
  if (queue.write(input + 16, 16) != 8 || queue.peek(8).left != 16) return 3;
  queue.discard();
  if (queue.available() != 0) return 4;
  for (int i = 0; i < 10000; ++i) {
    if (queue.write(input, 7) != 7 || queue.peek(6).left != 6) return 5;
    queue.consume(7);
  }
  if (pcm16(1.1f) != 32767 || pcm16(-1.1f) != -32768 || pcm16(0) != 0) return 6;

  // About one minute in each direction of USB/I2S clock drift, with jittered
  // producer bursts. Steady audio must stay continuous and within range.
  for (int direction = -1; direction <= 1; direction += 2) {
    PlaybackBuffer buffer;
    StereoFrame host[512];
    for (auto &frame : host) frame = {12000, -12000};
    buffer.write(host, 512);
    double incoming = 0;
    float left[128], right[128];
    for (int block = 0; block < 21000; ++block) {
      incoming += 128.0 * (1.0 + direction * 0.0004);
      const auto frames = (uint32_t)incoming;
      incoming -= frames;
      if (buffer.write(host, frames) != frames) return 7;
      for (int i = 0; i < 128; ++i) { left[i] = 0; right[i] = 0; }
      buffer.mix(left, right, 128, 0.5f);
      if (block > 1000) {
        for (int i = 0; i < 128; ++i) {
          if (left[i] < 0.18f || left[i] > 0.19f || right[i] > -0.18f || right[i] < -0.19f) return 8;
        }
      }
    }
    buffer.reset();
    for (int i = 0; i < 128; ++i) { left[i] = 0.25f; right[i] = -0.25f; }
    buffer.mix(left, right, 128, 0.5f);
    if (left[127] != 0.25f || right[127] != -0.25f) return 9;
  }

  if (!usbAudioBegin()) return 10;
  onAudioEvent(nullptr, ARDUINO_USB_EVENTS, ARDUINO_USB_STARTED_EVENT, nullptr);
  arduino_usb_audio_card_event_data_t record{{UAC_INTERFACE_MIC, true}};
  arduino_usb_audio_card_event_data_t play{{UAC_INTERFACE_SPK, true}};
  onAudioEvent(nullptr, ARDUINO_USB_AUDIO_CARD_EVENTS, ARDUINO_USB_AUDIO_CARD_INTERFACE_ENABLE_EVENT, &record);
  onAudioEvent(nullptr, ARDUINO_USB_AUDIO_CARD_EVENTS, ARDUINO_USB_AUDIO_CARD_INTERFACE_ENABLE_EVENT, &play);
  float left[128] = {}, right[128] = {};
  usbAudioProcess(left, right, 128); // Observe new stream epoch and discard old playback.
  capture.discard();
  StereoFrame host[512];
  for (auto &frame : host) frame = {12000, -12000};
  onPlayback(host, sizeof(host));
  for (int i = 0; i < 128; ++i) { left[i] = 0.95f; right[i] = -0.95f; }
  usbAudioProcess(left, right, 128);
  if (left[127] != 1.0f || right[127] != -1.0f) return 11;
  if (capture.available() != 128 || capture.peek().left != pcm16(0.95f) || capture.peek().right != pcm16(-0.95f)) return 12;
  capture.discard();
  for (int i = 0; i < 128; ++i) { left[i] = 0.1f; right[i] = -0.1f; }
  usbAudioProcess(left, right, 128);
  if (capture.peek(127).left != pcm16(0.1f) || left[127] < 0.2f) return 13;
  onAudioEvent(nullptr, ARDUINO_USB_EVENTS, ARDUINO_USB_STOPPED_EVENT, nullptr);
  for (int i = 0; i < 128; ++i) { left[i] = 0.3f; right[i] = -0.3f; }
  usbAudioProcess(left, right, 128);
  if (left[127] != 0.3f || right[127] != -0.3f) return 14;
  return 0;
}
'''
cpp, dll = OUTPUT / 'test.cpp', OUTPUT / 'test.dll'
cpp.write_text(SCENARIO, encoding='utf-8')
compiler = Path('D:/Espressif/tools/esp-clang/16.0.1-fe4f10a809/esp-clang/bin/clang++.exe')
subprocess.run([compiler, '--target=x86_64-pc-windows-msvc', '-std=c++17', '-fuse-ld=lld',
                '-ffreestanding', '-fno-builtin', '-fno-exceptions', '-fno-rtti',
                '-mno-stack-arg-probe', '-shared', '-nostdlib', '-O2', '-I', OUTPUT,
                '-DFINGERSONIC_HW_MODEL=' + ('2' if sys.argv[1] == 'B' else '1'), '-I', ROOT, cpp, '-Wl,/noentry', '-o', dll], check=True)
lib = ctypes.CDLL(str(dll))
try:
    status = lib.check()
    assert status == 0, f'Production audio test failed at check {status}'
finally:
    _ctypes.FreeLibrary(lib._handle)
print('PASS: queues, stereo, saturation, clock drift, record before host mix, concurrent playback/record routing and offline local sound.')
