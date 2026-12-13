// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

// Set 1 for A or 2 for B. Identify the instrument in official Setting > About.
// If About is absent, select A. This is a build choice, not electrical detection.
#ifndef FINGERSONIC_HW_MODEL
#define FINGERSONIC_HW_MODEL 1
#endif
#if FINGERSONIC_HW_MODEL != 1 && FINGERSONIC_HW_MODEL != 2
#error "FINGERSONIC_HW_MODEL must be 1 (A) or 2 (B)"
#endif

namespace fingersonic {
constexpr bool modelB = FINGERSONIC_HW_MODEL == 2;
constexpr const char *model = modelB ? "B" : "A";
constexpr const char *dac = modelB ? "HT5010" : "MX5102";
constexpr int i2sMclk = modelB ? 4 : -1;
constexpr int i2sBclk = 40, i2sData = 41, i2sWord = 42;
constexpr int battery = 1;
constexpr int chargeStatus = modelB ? -1 : 2;
constexpr int standbyStatus = modelB ? -1 : 4;
constexpr int softPower = modelB ? -1 : 8;
constexpr int chargeDetect = modelB ? 8 : -1;
constexpr int chargeDetectThresholdMv = 2500;
constexpr int sda = 11, scl = 12;
constexpr int encoderA = 38, encoderB = 39, encoderButton = 47;
constexpr int joystickX = 6, joystickY = 5, joystickButton = 7;
constexpr int tftClock = 13, tftMosi = 14, tftCs = 10;
constexpr int tftDc = 18, tftReset = 21, tftBacklight = 9;
constexpr int led = 48, ledCount = 16;
constexpr uint8_t strings[6] = {1, 0, 3, 4, 6, 7}; // Physical strings 6 through 1.
constexpr uint8_t pitchDown = 2, pitchUp = 5, tempo = 9, meter = 8;
constexpr uint32_t sampleRate = 44100;
constexpr uint16_t mclkMultiple = 256;

// Feed calibrated GPIO8 mV for A, at about 100 ms intervals. For B, the
// instrument starts when supplied and GPIO8 only reports charging.
struct PowerGate {
  bool active = modelB;
  bool pending = false;
  uint32_t since = 0;

  constexpr void sample(uint32_t mv, uint32_t now, bool valid = true) {
    if (modelB) return;
    if (!valid) { pending = false; return; }
    const bool crossing = active ? mv <= 2600 : mv >= 2600;
    if (!crossing) { pending = false; return; }
    if (!pending) { pending = true; since = now; }
    const uint32_t wait = active ? 200 : 100;
    if (uint32_t(now - since) >= wait) {
      active = !active;
      pending = false;
    }
  }
};
} // namespace fingersonic
