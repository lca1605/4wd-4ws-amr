#include "three_motor_output.hpp"

#include <Arduino.h>

#include "three_motor_test_config.hpp"

namespace three_motor_test {

void ThreeMotorOutput::beginSafe()
{
  TCCR3A = 0U;
  TCCR3B = 0U;
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    digitalWrite(kMotorConfigs[index].pwmPin, LOW);
    pinMode(kMotorConfigs[index].pwmPin, OUTPUT);
  }
  configureTimer3For1Khz();
  stopAll();
}

void ThreeMotorOutput::setAllDutyPermille(const uint16_t dutyPermille)
{
  if (dutyPermille == 0U) {
    stopAll();
    return;
  }
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    writePwm(kMotorConfigs[index].pwmPin, dutyPermille);
  }
}

void ThreeMotorOutput::setOnlyMotorDutyPermille(
  const uint8_t motorIndex, const uint16_t dutyPermille)
{
  stopAll();
  if (motorIndex < kMotorCount && dutyPermille > 0U) {
    writePwm(kMotorConfigs[motorIndex].pwmPin, dutyPermille);
  }
}

void ThreeMotorOutput::stopAll()
{
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    writePwm(kMotorConfigs[index].pwmPin, 0U);
  }
}

void ThreeMotorOutput::configureTimer3For1Khz()
{
  // D5/D2/D3 la OC3A/B/C; Timer3 mode 14 cho ba kenh cung tan so 1 kHz.
  ICR3 = kPwmTimerTop;
  OCR3A = 0U;
  OCR3B = 0U;
  OCR3C = 0U;
  TCCR3A = _BV(WGM31);
  TCCR3B = _BV(WGM33) | _BV(WGM32) | _BV(CS31);
}

void ThreeMotorOutput::writePwm(const uint8_t pin, const uint16_t dutyPermille)
{
  if (dutyPermille == 0U) {
    if (pin == 5U) {
      TCCR3A &= static_cast<uint8_t>(~_BV(COM3A1));
    } else if (pin == 2U) {
      TCCR3A &= static_cast<uint8_t>(~_BV(COM3B1));
    } else if (pin == 3U) {
      TCCR3A &= static_cast<uint8_t>(~_BV(COM3C1));
    }
    digitalWrite(pin, LOW);
    return;
  }

  const uint16_t compare = dutyPermilleToCompare(dutyPermille, kPwmTimerTop);
  if (pin == 5U) {
    OCR3A = compare;
    TCCR3A |= _BV(COM3A1);
  } else if (pin == 2U) {
    OCR3B = compare;
    TCCR3A |= _BV(COM3B1);
  } else if (pin == 3U) {
    OCR3C = compare;
    TCCR3A |= _BV(COM3C1);
  }
}

}  // namespace three_motor_test
