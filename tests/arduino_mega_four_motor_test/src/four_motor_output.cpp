#include "four_motor_output.hpp"

#include <Arduino.h>

#include "four_motor_test_config.hpp"

namespace four_motor_test {
namespace {

void configureControlPinSafe(const ControlPinConfig &config)
{
  if (!config.configured || config.pin == kUnusedPin) {
    if (config.pin != kUnusedPin) {
      pinMode(config.pin, INPUT);
    }
    return;
  }
  digitalWrite(config.pin, config.safeHigh ? HIGH : LOW);
  pinMode(config.pin, OUTPUT);
}

void writeControlPin(const ControlPinConfig &config, const bool runState)
{
  if (!config.configured || config.pin == kUnusedPin) {
    return;
  }
  const bool high = runState ? config.runHigh : config.safeHigh;
  digitalWrite(config.pin, high ? HIGH : LOW);
}

}  // namespace

FourMotorOutput::FourMotorOutput() : commandedDutyPermille_(0U)
{
}

void FourMotorOutput::beginSafe()
{
  // Tắt compare trước khi đổi timer để mọi PWM giữ LOW trong lúc khởi tạo.
  TCCR3A = 0U;
  TCCR3B = 0U;
  TCCR4A = 0U;
  TCCR4B = 0U;
  for (uint8_t index = 0U; index < kForcedLowPwmPinCount; ++index) {
    digitalWrite(kForcedLowPwmPins[index], LOW);
    pinMode(kForcedLowPwmPins[index], OUTPUT);
  }
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    digitalWrite(kMotorConfigs[index].pwmPin, LOW);
    pinMode(kMotorConfigs[index].pwmPin, OUTPUT);
  }
  configureControlPinsSafe();
  configureTimers1Khz();
  stopAll();
}

void FourMotorOutput::setAllDutyPermille(const uint16_t dutyPermille)
{
  if (dutyPermille == 0U) {
    stopAll();
    return;
  }
  setControlPinsForRun();
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    const uint16_t motorDutyPermille = kMotorConfigs[index].enabled ? dutyPermille : 0U;
    writePwm(kMotorConfigs[index].pwmPin, motorDutyPermille);
  }
  commandedDutyPermille_ = dutyPermille;
}

void FourMotorOutput::stopAll()
{
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    writePwm(kMotorConfigs[index].pwmPin, 0U);
  }
  setControlPinsSafe();
  commandedDutyPermille_ = 0U;
}

uint16_t FourMotorOutput::commandedDutyPermille() const
{
  return commandedDutyPermille_;
}

void FourMotorOutput::configureTimers1Khz()
{
  // Timer3/4 Fast PWM mode 14, prescaler 8: 16 MHz / (8 * 2000) = 1 kHz.
  ICR3 = kPwmTimerTop;
  OCR3A = 0U;
  TCCR3A = _BV(WGM31);
  TCCR3B = _BV(WGM33) | _BV(WGM32) | _BV(CS31);

  ICR4 = kPwmTimerTop;
  OCR4A = 0U;
  OCR4B = 0U;
  OCR4C = 0U;
  TCCR4A = _BV(WGM41);
  TCCR4B = _BV(WGM43) | _BV(WGM42) | _BV(CS41);
}

void FourMotorOutput::configureControlPinsSafe()
{
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    configureControlPinSafe(kMotorConfigs[index].brake);
    configureControlPinSafe(kMotorConfigs[index].stop);
  }
}

void FourMotorOutput::setControlPinsForRun()
{
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    writeControlPin(kMotorConfigs[index].brake, true);
    writeControlPin(kMotorConfigs[index].stop, true);
  }
}

void FourMotorOutput::setControlPinsSafe()
{
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    writeControlPin(kMotorConfigs[index].brake, false);
    writeControlPin(kMotorConfigs[index].stop, false);
  }
}

void FourMotorOutput::writePwm(const uint8_t pwmPin, const uint16_t dutyPermille)
{
  if (dutyPermille == 0U) {
    if (pwmPin == 5U) {
      TCCR3A &= static_cast<uint8_t>(~_BV(COM3A1));
    } else if (pwmPin == 6U) {
      TCCR4A &= static_cast<uint8_t>(~_BV(COM4A1));
    } else if (pwmPin == 7U) {
      TCCR4A &= static_cast<uint8_t>(~_BV(COM4B1));
    } else if (pwmPin == 8U) {
      TCCR4A &= static_cast<uint8_t>(~_BV(COM4C1));
    } else if (pwmPin == 9U) {
      analogWrite(pwmPin, 0U);
    }
    digitalWrite(pwmPin, LOW);
    return;
  }

  const uint16_t compare = dutyPermilleToCompare(dutyPermille, kPwmTimerTop);
  if (pwmPin == 5U) {
    OCR3A = compare;
    TCCR3A |= _BV(COM3A1);
  } else if (pwmPin == 6U) {
    OCR4A = compare;
    TCCR4A |= _BV(COM4A1);
  } else if (pwmPin == 7U) {
    OCR4B = compare;
    TCCR4A |= _BV(COM4B1);
  } else if (pwmPin == 8U) {
    OCR4C = compare;
    TCCR4A |= _BV(COM4C1);
  } else if (pwmPin == 9U) {
    // D9 dùng Timer2B mặc định của Arduino (~490 Hz), nằm trong dải driver.
    analogWrite(pwmPin, dutyPermilleToPwm8Bit(dutyPermille));
  }
}

}  // namespace four_motor_test
