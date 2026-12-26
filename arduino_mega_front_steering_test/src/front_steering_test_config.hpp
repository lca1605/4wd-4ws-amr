#pragma once

#include <stdint.h>

namespace front_steering_test {

constexpr uint32_t kSerialBaudRate = 115200UL;
constexpr uint8_t kRpwmPin = 44U;
constexpr uint8_t kLpwmPin = 45U;
constexpr uint8_t kRightEnablePin = 34U;
constexpr uint8_t kLeftEnablePin = 35U;
constexpr uint8_t kEncoderC1Pin = 20U;
constexpr uint8_t kEncoderC2Pin = 21U;

constexpr uint16_t kMaxDutyPermille = 1000U;
constexpr uint8_t kLineCapacity = 64U;

}  // namespace front_steering_test
