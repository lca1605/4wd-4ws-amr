#pragma once

#include <stdint.h>

namespace three_motor_test {

enum class ControllerMode : uint8_t { Stopped, Running, Ramping, WatchdogStopped };
enum class CommandResult : uint8_t { Ok, MotorNotFound, DutyOutOfRange, RampDurationOutOfRange };

constexpr uint8_t kAllMotors = 0xFFU;

struct ControllerConfig {
  uint16_t maxDutyPermille;
  uint32_t watchdogTimeoutMs;
  uint32_t minRampDurationMs;
  uint32_t maxRampDurationMs;
};

struct ControllerStatus {
  ControllerMode mode;
  uint16_t requestedDutyPermille;
  uint16_t currentDutyPermille;
  bool watchdogArmed;
  uint32_t watchdogRemainingMs;
  uint8_t activeMotorIndex;
};

class MotorOutput {
 public:
  virtual ~MotorOutput() = default;
  virtual void beginSafe() = 0;
  virtual void setAllDutyPermille(uint16_t dutyPermille) = 0;
  virtual void setOnlyMotorDutyPermille(uint8_t motorIndex, uint16_t dutyPermille) = 0;
  virtual void stopAll() = 0;
};

bool isDutyValid(uint16_t dutyPermille, uint16_t maxDutyPermille);
uint16_t dutyPermilleToCompare(uint16_t dutyPermille, uint16_t timerTop);

class ThreeMotorController {
 public:
  ThreeMotorController(MotorOutput &output, const ControllerConfig &config);

  void begin(uint32_t nowMs);
  CommandResult run(uint16_t dutyPermille, uint32_t nowMs);
  CommandResult runMotor(uint8_t motorIndex, uint16_t dutyPermille, uint32_t nowMs);
  CommandResult ramp(uint16_t dutyPermille, uint32_t durationMs, uint32_t nowMs);
  void stop(uint32_t nowMs);
  void keepAlive(uint32_t nowMs);
  void update(uint32_t nowMs);
  ControllerStatus status(uint32_t nowMs) const;

 private:
  void applyDuty(uint16_t dutyPermille);
  void stopWithMode(ControllerMode mode, uint32_t nowMs);

  MotorOutput &output_;
  ControllerConfig config_;
  ControllerMode mode_;
  uint16_t requestedDutyPermille_;
  uint16_t currentDutyPermille_;
  uint16_t rampStartDutyPermille_;
  uint32_t rampStartMs_;
  uint32_t rampDurationMs_;
  uint32_t lastCommandMs_;
  bool watchdogArmed_;
  uint8_t activeMotorIndex_;
};

}  // namespace three_motor_test
