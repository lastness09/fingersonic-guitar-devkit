// SPDX-License-Identifier: Apache-2.0
// Serial control: t = short low-level tone, u = enter the installed App1.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>
#include <driver/i2s_std.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <math.h>
#include "FingersonicBoard.h"

namespace board = fingersonic;
Adafruit_MPR121 touch;
i2s_chan_handle_t audio = nullptr;
board::PowerGate power;
bool touchReady = false;
bool audioReady = false;
uint32_t lastPowerMs = 0, lastLogMs = 0, toneUntilMs = 0;
uint16_t phase = 0;

bool startAudio() {
  i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  channel.dma_desc_num = 2;
  channel.dma_frame_num = 256;
  esp_err_t error = i2s_new_channel(&channel, &audio, nullptr);
  if (error != ESP_OK) return false;
  i2s_std_config_t config = {};
  config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(board::sampleRate);
  config.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
  config.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  config.gpio_cfg.mclk = board::i2sMclk < 0 ? I2S_GPIO_UNUSED : gpio_num_t(board::i2sMclk);
  config.gpio_cfg.bclk = gpio_num_t(board::i2sBclk);
  config.gpio_cfg.ws = gpio_num_t(board::i2sWord);
  config.gpio_cfg.dout = gpio_num_t(board::i2sData);
  config.gpio_cfg.din = I2S_GPIO_UNUSED;
  error = i2s_channel_init_std_mode(audio, &config);
  if (error == ESP_OK) error = i2s_channel_enable(audio);
  if (error != ESP_OK) {
    i2s_del_channel(audio);
    audio = nullptr;
    return false;
  }
  return true;
}

void enterUploader() {
  const esp_partition_t *app1 = esp_partition_find_first(
      ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
  if (!app1 || esp_ota_set_boot_partition(app1) != ESP_OK) {
    Serial.println("App1 is unavailable. Staying in diagnostics.");
    return;
  }
  toneUntilMs = 0;
  if (audioReady) i2s_channel_disable(audio);
  Serial.println("Starting installed App1. Join Fingersonic Wi-Fi to upload App0.");
  Serial.flush();
  esp_restart();
}

void setup() {
  Serial.begin(115200);
  Serial.printf("Fingersonic hardware diagnostics; selected model %s, DAC %s\n", board::model, board::dac);
  pinMode(board::encoderA, INPUT_PULLUP);
  pinMode(board::encoderB, INPUT_PULLUP);
  pinMode(board::encoderButton, INPUT_PULLUP);
  pinMode(board::joystickButton, INPUT_PULLUP);
  if (!board::modelB) {
    pinMode(board::chargeStatus, INPUT);
    pinMode(board::standbyStatus, INPUT);
    pinMode(board::softPower, INPUT_PULLDOWN);
  }
  analogReadResolution(12);
  for (int pin : {board::battery, board::joystickX, board::joystickY, 8}) {
    (void)analogRead(pin);
    analogSetPinAttenuation(pin, ADC_11db);
  }
  // One loop owns all ADC, I2C and I2S access in this small example.
  (void)analogReadMilliVolts(board::battery);
  (void)analogReadMilliVolts(8);
}

void loop() {
  const uint32_t now = millis();
  if (now - lastPowerMs >= 100) {
    lastPowerMs = now;
    const uint32_t mv = analogReadMilliVolts(8);
    power.sample(mv, now, mv != 0 || digitalRead(8) == LOW);
  }
  if (Serial.available()) {
    const int command = Serial.read();
    if (command == 'u') enterUploader();
    if (command == 't' && power.active) toneUntilMs = now + 150;
  }
  if (power.active && !audioReady) {
    Wire.begin(board::sda, board::scl);
    for (uint8_t address = 0x5A; address <= 0x5D && !touchReady; ++address) {
      touchReady = touch.begin(address, &Wire);
    }
    if (!touchReady) {
      Serial.println("MPR121 initialization failed. Check the selected model and touch bus.");
      delay(500);
      return;
    }
    Wire.setClock(400000);
    for (uint8_t electrode = 0; electrode < 12; ++electrode) {
      const bool pad = electrode == 2 || electrode == 5 || electrode == 8 || electrode == 9;
      touch.writeRegister(0x41 + 2 * electrode, electrode >= 10 ? 12 : pad ? 4 : 7);
      touch.writeRegister(0x42 + 2 * electrode, electrode >= 10 ? 6 : pad ? 4 : 7);
    }
    audioReady = startAudio();
    if (!audioReady) {
      Serial.println("I2S initialization failed.");
      delay(500);
      return;
    }
  }
  if (now - lastLogMs >= 500) {
    lastLogMs = now;
    const uint32_t batteryMv = analogReadMilliVolts(board::battery) * 3;
    Serial.printf("model=%s runtime=%d battery_mV=%lu x=%d y=%d sw=%d enc=%d%d/%d touch=0x%03X ",
        board::model, power.active, static_cast<unsigned long>(batteryMv),
        analogRead(board::joystickX), analogRead(board::joystickY), digitalRead(board::joystickButton),
        digitalRead(board::encoderA), digitalRead(board::encoderB), digitalRead(board::encoderButton),
        touchReady ? touch.touched() & 0x0FFF : 0);
    if (board::modelB) {
      const uint32_t mv = analogReadMilliVolts(board::chargeDetect);
      Serial.printf("charge_mV=%lu charging=%d MCLK=4\n", static_cast<unsigned long>(mv), mv > 2500);
    } else {
      Serial.printf("CHRG=%d STDBY=%d power_mV=%lu MCLK=unused\n",
          digitalRead(board::chargeStatus), digitalRead(board::standbyStatus),
          static_cast<unsigned long>(analogReadMilliVolts(board::softPower)));
    }
  }
  if (audioReady) {
    int16_t pcm[128 * 2] = {};
    const bool tone = power.active && int32_t(toneUntilMs - now) > 0;
    for (size_t frame = 0; frame < 128; ++frame) {
      const int16_t value = tone ? int16_t(900.0f * sinf(phase * (2.0f * PI / 65536.0f))) : 0;
      pcm[frame * 2] = value;
      pcm[frame * 2 + 1] = value;
      phase += uint16_t(440UL * 65536UL / board::sampleRate);
    }
    size_t offset = 0;
    while (offset < sizeof(pcm)) {
      size_t written = 0;
      const esp_err_t error = i2s_channel_write(audio, reinterpret_cast<uint8_t *>(pcm) + offset,
                                               sizeof(pcm) - offset, &written, 100);
      if (error != ESP_OK || written == 0) break;
      offset += written;
    }
  } else {
    delay(1);
  }
}
