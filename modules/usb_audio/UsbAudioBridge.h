// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stddef.h>

// Called once after I2S is ready and once per rendered synth block respectively.
bool usbAudioBegin();
void usbAudioProcess(float* left, float* right, size_t frames);
