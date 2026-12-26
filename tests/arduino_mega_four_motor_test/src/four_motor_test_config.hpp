#pragma once

#include <stdint.h>

namespace four_motor_test {

constexpr uint8_t kUnusedPin = 0xFFU;

struct ControlPinConfig {
  uint8_t pin;
  bool configured;
  bool safeHigh;
  bool runHigh;
};

struct MotorConfig {
  const char *name;
  uint8_t pwmPin;
  bool enabled;
  ControlPinConfig brake;
  ControlPinConfig stop;
};

// Chỉ D6 được xác nhận nối P của ZS-X11H; BRAKE/STOP đang để rời.
constexpr bool kHardwareConfigurationConfirmed = true;
constexpr bool kAutoRunOnBoot = true;
constexpr uint16_t kAutoRunDutyPermille = 520;
constexpr uint16_t kMaxDutyPermille = 800;
constexpr uint32_t kWatchdogTimeoutMs = 15000UL;
constexpr uint32_t kMinRampDurationMs = 100UL;
constexpr uint32_t kMaxRampDurationMs = 10000UL;
constexpr uint32_t kSerialBaudRate = 115200UL;
constexpr uint16_t kPwmTimerTop = 1999U;
constexpr uint8_t kLineCapacity = 80U;

// D9 là đường duy nhất được phép phát PWM trong lần test chẩn đoán này.
// Các chân PWM motor đề xuất vẫn bị ép LOW để không kích hoạt driver khác.
constexpr uint8_t kForcedLowPwmPins[] = {5U, 6U, 7U, 8U};
constexpr uint8_t kForcedLowPwmPinCount =
  sizeof(kForcedLowPwmPins) / sizeof(kForcedLowPwmPins[0]);

// BRAKE/STOP đều để high-impedance vì người dùng xác nhận không đấu các chân này.
constexpr MotorConfig kMotorConfigs[] = {
  {"M1_RED", 5U, false, {26U, false, false, false}, {30U, false, false, false}},
  {"M2_RED_DIAGNOSTIC", 9U, true, {27U, false, false, false}, {31U, false, false, false}},
  {"M3_RED", 7U, false, {28U, false, false, false}, {32U, false, false, false}},
  {"M4_YELLOW", 8U, false, {29U, false, false, false}, {kUnusedPin, false, false, false}},
};

constexpr uint8_t kMotorCount = sizeof(kMotorConfigs) / sizeof(kMotorConfigs[0]);
static_assert(kMotorCount == 4U, "Firmware test phải cấu hình đúng bốn motor");

}  // namespace four_motor_test
