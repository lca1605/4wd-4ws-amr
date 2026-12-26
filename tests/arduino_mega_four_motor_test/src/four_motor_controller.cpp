#include "four_motor_controller.hpp"

namespace four_motor_test {

uint16_t clampDutyPermille(const uint16_t dutyPermille, const uint16_t maxDutyPermille)
{
  return dutyPermille > maxDutyPermille ? maxDutyPermille : dutyPermille;
}

bool isDutyValid(const uint16_t dutyPermille, const uint16_t maxDutyPermille)
{
  return dutyPermille <= maxDutyPermille;
}

uint16_t dutyPermilleToCompare(const uint16_t dutyPermille, const uint16_t timerTop)
{
  if (dutyPermille == 0U) {
    return 0U;
  }
  if (dutyPermille >= 1000U) {
    return timerTop;
  }

  const uint32_t timerCounts = static_cast<uint32_t>(timerTop) + 1UL;
  const uint32_t highCounts =
    (static_cast<uint32_t>(dutyPermille) * timerCounts + 999UL) / 1000UL;
  return static_cast<uint16_t>(highCounts - 1UL);
}

uint8_t dutyPermilleToPwm8Bit(const uint16_t dutyPermille)
{
  if (dutyPermille >= 1000U) {
    return 255U;
  }
  return static_cast<uint8_t>(
    (static_cast<uint32_t>(dutyPermille) * 255UL + 500UL) / 1000UL);
}

FourMotorController::FourMotorController(MotorOutput &output, const ControllerConfig &config)
  : output_(output),
    config_(config),
    mode_(ControllerMode::Stopped),
    requestedDutyPermille_(0U),
    currentDutyPermille_(0U),
    rampStartDutyPermille_(0U),
    rampStartMs_(0UL),
    rampDurationMs_(0UL),
    lastCommandMs_(0UL),
    watchdogArmed_(false)
{
}

void FourMotorController::begin(const uint32_t nowMs)
{
  output_.beginSafe();
  stopWithMode(ControllerMode::Stopped, nowMs);
}

CommandResult FourMotorController::run(const uint16_t dutyPermille, const uint32_t nowMs)
{
  if (!config_.hardwareConfirmed) {
    return CommandResult::HardwareNotConfirmed;
  }
  if (!isDutyValid(dutyPermille, config_.maxDutyPermille)) {
    return CommandResult::DutyOutOfRange;
  }
  if (dutyPermille == 0U) {
    stop(nowMs);
    return CommandResult::Ok;
  }

  requestedDutyPermille_ = dutyPermille;
  applyDuty(dutyPermille);
  mode_ = ControllerMode::Running;
  lastCommandMs_ = nowMs;
  watchdogArmed_ = true;
  return CommandResult::Ok;
}

CommandResult FourMotorController::ramp(
  const uint16_t dutyPermille, const uint32_t durationMs, const uint32_t nowMs)
{
  if (!config_.hardwareConfirmed) {
    return CommandResult::HardwareNotConfirmed;
  }
  if (!isDutyValid(dutyPermille, config_.maxDutyPermille)) {
    return CommandResult::DutyOutOfRange;
  }
  if (durationMs < config_.minRampDurationMs || durationMs > config_.maxRampDurationMs) {
    return CommandResult::RampDurationOutOfRange;
  }

  requestedDutyPermille_ = dutyPermille;
  rampStartDutyPermille_ = currentDutyPermille_;
  rampStartMs_ = nowMs;
  rampDurationMs_ = durationMs;
  mode_ = ControllerMode::Ramping;
  lastCommandMs_ = nowMs;
  watchdogArmed_ = currentDutyPermille_ > 0U || dutyPermille > 0U;
  return CommandResult::Ok;
}

void FourMotorController::stop(const uint32_t nowMs)
{
  stopWithMode(ControllerMode::Stopped, nowMs);
}

void FourMotorController::keepAlive(const uint32_t nowMs)
{
  if (watchdogArmed_) {
    lastCommandMs_ = nowMs;
  }
}

void FourMotorController::update(const uint32_t nowMs)
{
  if (watchdogArmed_ && nowMs - lastCommandMs_ >= config_.watchdogTimeoutMs) {
    stopWithMode(ControllerMode::WatchdogStopped, nowMs);
    return;
  }
  if (mode_ != ControllerMode::Ramping) {
    return;
  }

  const uint32_t elapsedMs = nowMs - rampStartMs_;
  if (elapsedMs >= rampDurationMs_) {
    applyDuty(requestedDutyPermille_);
    if (requestedDutyPermille_ == 0U) {
      stopWithMode(ControllerMode::Stopped, nowMs);
    } else {
      mode_ = ControllerMode::Running;
    }
    return;
  }

  const int32_t dutyDelta =
    static_cast<int32_t>(requestedDutyPermille_) - static_cast<int32_t>(rampStartDutyPermille_);
  const int32_t interpolatedDuty = static_cast<int32_t>(rampStartDutyPermille_) +
    dutyDelta * static_cast<int32_t>(elapsedMs) / static_cast<int32_t>(rampDurationMs_);
  applyDuty(static_cast<uint16_t>(interpolatedDuty));
}

ControllerStatus FourMotorController::status(const uint32_t nowMs) const
{
  uint32_t watchdogRemainingMs = 0UL;
  if (watchdogArmed_) {
    const uint32_t elapsedMs = nowMs - lastCommandMs_;
    watchdogRemainingMs = elapsedMs >= config_.watchdogTimeoutMs
      ? 0UL
      : config_.watchdogTimeoutMs - elapsedMs;
  }
  return {
    mode_, requestedDutyPermille_, currentDutyPermille_, watchdogArmed_, watchdogRemainingMs};
}

void FourMotorController::applyDuty(const uint16_t dutyPermille)
{
  const uint16_t safeDutyPermille = clampDutyPermille(dutyPermille, config_.maxDutyPermille);
  if (safeDutyPermille == currentDutyPermille_) {
    return;
  }
  output_.setAllDutyPermille(safeDutyPermille);
  currentDutyPermille_ = safeDutyPermille;
}

void FourMotorController::stopWithMode(const ControllerMode mode, const uint32_t nowMs)
{
  output_.stopAll();
  mode_ = mode;
  requestedDutyPermille_ = 0U;
  currentDutyPermille_ = 0U;
  rampStartDutyPermille_ = 0U;
  rampStartMs_ = nowMs;
  rampDurationMs_ = 0UL;
  lastCommandMs_ = nowMs;
  watchdogArmed_ = false;
}

}  // namespace four_motor_test
