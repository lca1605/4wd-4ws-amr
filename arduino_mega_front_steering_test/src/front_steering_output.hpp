#pragma once

#include "front_steering_controller.hpp"

namespace front_steering_test {

class FrontSteeringOutput final : public SteeringOutput {
 public:
  void beginSafe() override;
  void drive(DriveSide side, uint8_t pwmValue) override;
  void stop() override;
};

}  // namespace front_steering_test
