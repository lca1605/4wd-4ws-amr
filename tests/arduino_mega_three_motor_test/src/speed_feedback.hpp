#pragma once

#include <stdint.h>

namespace three_motor_test {

struct SpeedFeedbackStatus {
  uint32_t totalPulses;
  uint32_t frequencyMilliHz;
  bool levelHigh;
};

void beginSpeedFeedback(uint32_t nowMs);
void updateSpeedFeedback(uint32_t nowMs);
SpeedFeedbackStatus getSpeedFeedback(uint8_t motorIndex);
void onSpeedPulsePortChange();

}  // namespace three_motor_test
