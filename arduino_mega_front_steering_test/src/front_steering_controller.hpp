#pragma once

#include <stdint.h>

namespace front_steering_test {

enum class DriveSide : uint8_t { Rpwm, Lpwm };
enum class ControllerMode : uint8_t { Stopped, MovingTimed, MovingSteps };
enum class CommandResult : uint8_t { Ok, DutyOutOfRange, DurationOutOfRange, StepsOutOfRange };

class SteeringOutput {
 public:
  virtual ~SteeringOutput() = default;
  virtual void beginSafe() = 0;
  virtual void drive(DriveSide side, uint8_t pwmValue) = 0;
  virtual void stop() = 0;
};

struct ControllerConfig { uint16_t maxDutyPermille; };

struct ControllerStatus {
  ControllerMode mode;
  DriveSide side;
  uint16_t dutyPermille;
  uint32_t remainingMs;
  uint32_t targetSteps;
  uint32_t movedSteps;
};

uint8_t dutyPermilleToPwm8Bit(uint16_t dutyPermille);

class FrontSteeringController {
 public:
  FrontSteeringController(SteeringOutput &output, const ControllerConfig &config);
  void begin(uint32_t nowMs);
  CommandResult move(DriveSide side, uint16_t dutyPermille, uint32_t durationMs,
                     uint32_t nowMs);
  CommandResult moveSteps(DriveSide side, uint16_t dutyPermille, uint32_t targetSteps,
                          uint32_t nowMs, int32_t encoderCount);
  void stop(uint32_t nowMs);
  void update(uint32_t nowMs, int32_t encoderCount);
  ControllerStatus status(uint32_t nowMs, int32_t encoderCount) const;

 private:
  SteeringOutput &output_;
  ControllerConfig config_;
  ControllerMode mode_;
  DriveSide side_;
  uint16_t dutyPermille_;
  uint32_t startedMs_;
  uint32_t durationMs_;
  uint32_t targetSteps_;
  int32_t startEncoderCount_;
};

}  // namespace front_steering_test
