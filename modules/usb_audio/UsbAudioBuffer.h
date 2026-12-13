// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace GuitarAudio {

struct StereoFrame {
  int16_t left;
  int16_t right;
};

// One producer and one consumer. Only the consumer advances or discards reads.
template <uint32_t Capacity>
class FrameQueue {
  static_assert(Capacity && (Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
  uint32_t available() const {
    const auto read = __atomic_load_n(&read_, __ATOMIC_ACQUIRE);
    const auto written = __atomic_load_n(&written_, __ATOMIC_ACQUIRE);
    return written - read;
  }

  uint32_t write(const StereoFrame* frames, uint32_t count) {
    const auto written = __atomic_load_n(&written_, __ATOMIC_RELAXED);
    const auto read = __atomic_load_n(&read_, __ATOMIC_ACQUIRE);
    const uint32_t free = Capacity - (written - read);
    if (count > free) count = free;
    for (uint32_t i = 0; i < count; ++i) frames_[(written + i) & (Capacity - 1)] = frames[i];
    __atomic_store_n(&written_, written + count, __ATOMIC_RELEASE);
    return count;
  }

  StereoFrame peek(uint32_t offset = 0) const {
    return frames_[(__atomic_load_n(&read_, __ATOMIC_RELAXED) + offset) & (Capacity - 1)];
  }

  void consume(uint32_t count) {
    const auto read = __atomic_load_n(&read_, __ATOMIC_RELAXED);
    __atomic_store_n(&read_, read + count, __ATOMIC_RELEASE);
  }

  void discard() {
    __atomic_store_n(&read_, __atomic_load_n(&written_, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);
  }

private:
  StereoFrame frames_[Capacity]{};
  uint32_t read_ = 0;
  uint32_t written_ = 0;
};

inline float limit(float value) {
  if (value > 1.0f) return 1.0f;
  if (value < -1.0f) return -1.0f;
  return value;
}

inline int16_t pcm16(float value) {
  if (value >= 1.0f) return 32767;
  if (value <= -1.0f) return -32768;
  return static_cast<int16_t>(value * 32767.0f);
}

// USB and the I2S DAC have independent clocks. A small, smoothed rate correction
// keeps the playback queue near its target instead of dropping a frame at a time.
class PlaybackBuffer {
public:
  static constexpr uint32_t capacity = 2048;
  static constexpr uint32_t target = 384;

  uint32_t write(const StereoFrame* frames, uint32_t count) { return queue_.write(frames, count); }

  void reset() {
    queue_.discard();
    started_ = false;
    phase_ = 0.0f;
    smoothedFill_ = target;
    lastLeft_ = lastRight_ = 0.0f;
    tail_ = 0;
    fadeIn_ = 0;
  }

  void mix(float* left, float* right, size_t count, float gain) {
    const auto available = queue_.available();
    if (!started_ && available >= target) {
      started_ = true;
      phase_ = 0.0f;
      smoothedFill_ = available;
      fadeIn_ = 32;
    }
    smoothedFill_ += 0.02f * (static_cast<float>(available) - smoothedFill_);
    float step = 1.0f + 0.00001f * (smoothedFill_ - target);
    if (step < 0.995f) step = 0.995f;
    if (step > 1.005f) step = 1.005f;

    for (size_t i = 0; i < count; ++i) {
      float hostLeft = 0.0f;
      float hostRight = 0.0f;
      if (started_) {
        const auto advance = static_cast<uint32_t>(phase_ + step);
        if (queue_.available() >= 2 && queue_.available() >= advance) {
          const auto first = queue_.peek();
          const auto next = queue_.peek(1);
          hostLeft = (first.left + (next.left - first.left) * phase_) / 32768.0f;
          hostRight = (first.right + (next.right - first.right) * phase_) / 32768.0f;
          if (fadeIn_) {
            const float fade = (32 - fadeIn_--) / 32.0f;
            hostLeft *= fade;
            hostRight *= fade;
          }
          phase_ += step - advance;
          queue_.consume(advance);
          lastLeft_ = hostLeft;
          lastRight_ = hostRight;
          tail_ = 32;
        } else {
          started_ = false;
          phase_ = 0.0f;
        }
      }
      if (!started_ && tail_) {
        const float fade = tail_-- / 32.0f;
        hostLeft = lastLeft_ * fade;
        hostRight = lastRight_ * fade;
      }
      left[i] = limit(left[i] + gain * hostLeft);
      right[i] = limit(right[i] + gain * hostRight);
    }
  }

private:
  FrameQueue<capacity> queue_;
  bool started_ = false;
  float phase_ = 0.0f;
  float smoothedFill_ = target;
  float lastLeft_ = 0.0f;
  float lastRight_ = 0.0f;
  uint8_t tail_ = 0;
  uint8_t fadeIn_ = 0;
};

} // namespace GuitarAudio
