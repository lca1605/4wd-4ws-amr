#include "front_steering_controller.hpp"

#include <limits.h>

namespace front_steering_test {
namespace {

uint32_t absoluteEncoderDelta(const int32_t currentCount, const int32_t startCount)
{
  const int64_t delta = static_cast<int64_t>(currentCount) - startCount;
  const uint64_t absoluteDelta = static_cast<uint64_t>(delta < 0 ? -delta : delta);
  return absoluteDelta > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(absoluteDelta);
}

}  // namespace

uint8_t dutyPermilleToPwm8Bit(const uint16_t dutyPermille)
{
  if (dutyPermille >= 1000U) return 255U;
  return static_cast<uint8_t>(
    (static_cast<uint32_t>(dutyPermille) * 255UL + 500UL) / 1000UL);
}

FrontSteeringController::FrontSteeringController(
  SteeringOutput &output, const ControllerConfig &config)
  : output_(output), config_(config), mode_(ControllerMode::Stopped),
    side_(DriveSide::Rpwm), dutyPermille_(0U), startedMs_(0UL), durationMs_(0UL),
    targetSteps_(0UL), startEncoderCount_(0L)
{
}

void FrontSteeringController::begin(const uint32_t nowMs)
{
  output_.beginSafe();
  stop(nowMs);
}

CommandResult FrontSteeringController::move(
  const DriveSide side, const uint16_t dutyPermille, const uint32_t durationMs,
  const uint32_t nowMs)
{
  if (dutyPermille == 0U || dutyPermille > config_.maxDutyPermille)
    return CommandResult::DutyOutOfRange;
  if (durationMs == 0UL) return CommandResult::DurationOutOfRange;
  output_.stop();
  output_.drive(side, dutyPermilleToPwm8Bit(dutyPermille));
  mode_ = ControllerMode::MovingTimed;
  side_ = side;
  dutyPermille_ = dutyPermille;
  startedMs_ = nowMs;
  durationMs_ = durationMs;
  targetSteps_ = 0UL;
  return CommandResult::Ok;
}

CommandResult FrontSteeringController::moveSteps(
  const DriveSide side, const uint16_t dutyPermille, const uint32_t targetSteps,
  const uint32_t nowMs, const int32_t encoderCount)
{
  if (dutyPermille == 0U || dutyPermille > config_.maxDutyPermille)
    return CommandResult::DutyOutOfRange;
  if (targetSteps == 0UL) return CommandResult::StepsOutOfRange;
  output_.stop();
  output_.drive(side, dutyPermilleToPwm8Bit(dutyPermille));
  mode_ = ControllerMode::MovingSteps;
  side_ = side;
  dutyPermille_ = dutyPermille;
  startedMs_ = nowMs;
  durationMs_ = 0UL;
  targetSteps_ = targetSteps;
  startEncoderCount_ = encoderCount;
  return CommandResult::Ok;
}

void FrontSteeringController::stop(const uint32_t nowMs)
{
  output_.stop();
  mode_ = ControllerMode::Stopped;
  dutyPermille_ = 0U;
  startedMs_ = nowMs;
  durationMs_ = 0UL;
  targetSteps_ = 0UL;
}

void FrontSteeringController::update(const uint32_t nowMs, const int32_t encoderCount)
{
  if (mode_ == ControllerMode::MovingTimed && nowMs - startedMs_ >= durationMs_) {
    stop(nowMs);
    return;
  }
  if (mode_ == ControllerMode::MovingSteps &&
      absoluteEncoderDelta(encoderCount, startEncoderCount_) >= targetSteps_) {
    stop(nowMs);
  }
}

ControllerStatus FrontSteeringController::status(
  const uint32_t nowMs, const int32_t encoderCount) const
{
  uint32_t remainingMs = 0UL;
  if (mode_ == ControllerMode::MovingTimed) {
    const uint32_t elapsedMs = nowMs - startedMs_;
    remainingMs = elapsedMs >= durationMs_ ? 0UL : durationMs_ - elapsedMs;
  }
  const uint32_t movedSteps = mode_ == ControllerMode::MovingSteps
    ? absoluteEncoderDelta(encoderCount, startEncoderCount_) : 0UL;
  return {mode_, side_, dutyPermille_, remainingMs, targetSteps_, movedSteps};
}

}  // namespace front_steering_test
