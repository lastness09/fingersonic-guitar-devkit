// SPDX-License-Identifier: Apache-2.0
#include "../include/FingersonicBoard.h"

using namespace fingersonic;
static_assert(i2sBclk == 40 && i2sData == 41 && i2sWord == 42, "Shared audio pins");
static_assert(pitchDown == 2 && pitchUp == 5 && tempo == 9 && meter == 8, "Upright pad mapping");
static_assert(strings[0] == 1 && strings[5] == 7, "Physical string order");

constexpr bool checkPowerGate() {
  PowerGate gate;
  if (modelB) {
    gate.sample(0, 0);
    gate.sample(0, 100000);
    gate.sample(3300, 200000);
    return gate.active;
  }
  if (gate.active) return false;
  gate.sample(2600, 1000);
  gate.sample(2600, 1099);
  if (gate.active) return false;
  gate.sample(2600, 1100);
  if (!gate.active) return false;
  gate.sample(0, 1200);
  gate.sample(0, 1399);
  if (!gate.active) return false;
  gate.sample(0, 1400);
  if (gate.active) return false;
  gate.sample(3300, 2000);
  gate.sample(3300, 2090, false); // A failed sample resets confirmation.
  gate.sample(3300, 2100);
  if (gate.active) return false;
  gate.sample(3300, 2200);
  if (!gate.active) return false;
  gate.sample(0, 0xFFFFFFA0U);
  gate.sample(0, 104); // 200 ms across uint32 wrap.
  return !gate.active;
}
static_assert(checkPowerGate(), "A/B startup, shutdown, invalid sample and time rollover");

#if FINGERSONIC_HW_MODEL == 1
static_assert(i2sMclk == -1 && chargeStatus == 2 && standbyStatus == 4, "A charger owns GPIO4");
static_assert(softPower == 8 && chargeDetect == -1, "A power input");
#else
static_assert(i2sMclk == 4 && chargeStatus == -1 && standbyStatus == -1, "B audio owns GPIO4");
static_assert(softPower == -1 && chargeDetect == 8, "B charge input");
static_assert(sampleRate * mclkMultiple == 11289600, "HT5010 master clock");
#endif
