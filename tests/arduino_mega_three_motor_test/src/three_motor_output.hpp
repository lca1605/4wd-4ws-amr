#pragma once

#include "three_motor_controller.hpp"

namespace three_motor_test {

class ThreeMotorOutput : public MotorOutput {
 public:
  void beginSafe() override;
  void setAllDutyPermille(uint16_t dutyPermille) override;
  void setOnlyMotorDutyPermille(uint8_t motorIndex, uint16_t dutyPermille) override;
  void stopAll() override;

 private:
  void configureTimer3For1Khz();
  void writePwm(uint8_t pin, uint16_t dutyPermille);
};

}  // namespace three_motor_test
