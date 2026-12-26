#include "front_steering_output.hpp"

#include <Arduino.h>

#include "front_steering_test_config.hpp"

namespace front_steering_test {

void FrontSteeringOutput::beginSafe()
{
  digitalWrite(kRpwmPin, LOW);
  digitalWrite(kLpwmPin, LOW);
  digitalWrite(kRightEnablePin, LOW);
  digitalWrite(kLeftEnablePin, LOW);
  pinMode(kRpwmPin, OUTPUT);
  pinMode(kLpwmPin, OUTPUT);
  pinMode(kRightEnablePin, OUTPUT);
  pinMode(kLeftEnablePin, OUTPUT);
}

void FrontSteeringOutput::drive(const DriveSide side, const uint8_t pwmValue)
{
  analogWrite(kRpwmPin, 0U);
  analogWrite(kLpwmPin, 0U);
  digitalWrite(kRpwmPin, LOW);
  digitalWrite(kLpwmPin, LOW);
  digitalWrite(kRightEnablePin, HIGH);
  digitalWrite(kLeftEnablePin, HIGH);
  analogWrite(side == DriveSide::Rpwm ? kRpwmPin : kLpwmPin, pwmValue);
}

void FrontSteeringOutput::stop()
{
  analogWrite(kRpwmPin, 0U);
  analogWrite(kLpwmPin, 0U);
  digitalWrite(kRpwmPin, LOW);
  digitalWrite(kLpwmPin, LOW);
  digitalWrite(kRightEnablePin, LOW);
  digitalWrite(kLeftEnablePin, LOW);
}

}  // namespace front_steering_test
