#pragma once

#include <stdint.h>

#include "four_motor_controller.hpp"

namespace four_motor_test {

class FourMotorOutput : public MotorOutput {
 public:
  FourMotorOutput();

  void beginSafe() override;
  void setAllDutyPermille(uint16_t dutyPermille) override;
  void stopAll() override;
  uint16_t commandedDutyPermille() const;

 private:
  void configureTimers1Khz();
  void configureControlPinsSafe();
  void setControlPinsForRun();
  void setControlPinsSafe();
  void writePwm(uint8_t pwmPin, uint16_t dutyPermille);

  uint16_t commandedDutyPermille_;
};

}  // namespace four_motor_test
