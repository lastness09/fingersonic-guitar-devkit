// SPDX-License-Identifier: Apache-2.0
#pragma once
#ifndef FINGERSONIC_HW_MODEL
#define FINGERSONIC_HW_MODEL 1
#endif
#if FINGERSONIC_HW_MODEL != 1 && FINGERSONIC_HW_MODEL != 2
#error "Select Model A (1) or B (2) for the whole application."
#endif
#ifndef SAMPLE_RATE
#define SAMPLE_RATE 44100
#endif
#ifndef CHANNEL_SAMPLE_BYTES
#define CHANNEL_SAMPLE_BYTES 2
#endif
#ifndef DMA_BUFFER_LEN
#define DMA_BUFFER_LEN 256
#endif
