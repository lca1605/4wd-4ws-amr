#pragma once

#include <stdint.h>

namespace three_motor_test {

struct MotorConfig {
  const char *name;
  uint8_t pwmPin;
  uint8_t speedPulsePin;
};

constexpr MotorConfig kMotorConfigs[] = {
  {"M1_RED", 5U, 62U},   // A8 tren Arduino Mega.
  {"M2_RED", 2U, 65U},   // A11 tren Arduino Mega.
  {"M3_RED", 3U, 68U},   // A14 tren Arduino Mega.
};

constexpr uint8_t kMotorCount = sizeof(kMotorConfigs) / sizeof(kMotorConfigs[0]);
static_assert(kMotorCount == 3U, "Firmware test phai cau hinh dung ba motor");

constexpr uint16_t kMaxDutyPermille = 500U;
constexpr uint32_t kWatchdogTimeoutMs = 10000UL;
constexpr uint32_t kMinRampDurationMs = 100UL;
constexpr uint32_t kMaxRampDurationMs = 60000UL;
constexpr uint32_t kSerialBaudRate = 115200UL;
constexpr uint16_t kPwmTimerTop = 1999U;
constexpr uint32_t kSpeedSamplePeriodMs = 1000UL;
constexpr uint8_t kLineCapacity = 80U;

// Datasheet khong cong bo kieu output S, nen khong tu keo len 5 V.
constexpr bool kUseInternalSpeedPullup = false;

}  // namespace three_motor_test
