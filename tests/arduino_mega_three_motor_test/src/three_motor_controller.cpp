#include "three_motor_controller.hpp"

namespace three_motor_test {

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
  const uint32_t counts = static_cast<uint32_t>(timerTop) + 1UL;
  const uint32_t highCounts =
    (static_cast<uint32_t>(dutyPermille) * counts + 999UL) / 1000UL;
  return static_cast<uint16_t>(highCounts - 1UL);
}

ThreeMotorController::ThreeMotorController(MotorOutput &output, const ControllerConfig &config)
  : output_(output), config_(config), mode_(ControllerMode::Stopped),
    requestedDutyPermille_(0U), currentDutyPermille_(0U), rampStartDutyPermille_(0U),
    rampStartMs_(0UL), rampDurationMs_(0UL), lastCommandMs_(0UL), watchdogArmed_(false),
    activeMotorIndex_(kAllMotors)
{
}

void ThreeMotorController::begin(const uint32_t nowMs)
{
  output_.beginSafe();
  stopWithMode(ControllerMode::Stopped, nowMs);
}

CommandResult ThreeMotorController::run(const uint16_t dutyPermille, const uint32_t nowMs)
{
  if (!isDutyValid(dutyPermille, config_.maxDutyPermille)) {
    return CommandResult::DutyOutOfRange;
  }
  if (dutyPermille == 0U) {
    stop(nowMs);
    return CommandResult::Ok;
  }
  requestedDutyPermille_ = dutyPermille;
  if (activeMotorIndex_ != kAllMotors || dutyPermille != currentDutyPermille_) {
    output_.setAllDutyPermille(dutyPermille);
    currentDutyPermille_ = dutyPermille;
  }
  activeMotorIndex_ = kAllMotors;
  mode_ = ControllerMode::Running;
  lastCommandMs_ = nowMs;
  watchdogArmed_ = true;
  return CommandResult::Ok;
}

CommandResult ThreeMotorController::runMotor(
  const uint8_t motorIndex, const uint16_t dutyPermille, const uint32_t nowMs)
{
  if (motorIndex >= 3U) {
    return CommandResult::MotorNotFound;
  }
  if (!isDutyValid(dutyPermille, config_.maxDutyPermille)) {
    return CommandResult::DutyOutOfRange;
  }
  if (dutyPermille == 0U) {
    stop(nowMs);
    return CommandResult::Ok;
  }

  output_.setOnlyMotorDutyPermille(motorIndex, dutyPermille);
  activeMotorIndex_ = motorIndex;
  requestedDutyPermille_ = dutyPermille;
  currentDutyPermille_ = dutyPermille;
  mode_ = ControllerMode::Running;
  lastCommandMs_ = nowMs;
  watchdogArmed_ = true;
  return CommandResult::Ok;
}

CommandResult ThreeMotorController::ramp(
  const uint16_t dutyPermille, const uint32_t durationMs, const uint32_t nowMs)
{
  if (!isDutyValid(dutyPermille, config_.maxDutyPermille)) {
    return CommandResult::DutyOutOfRange;
  }
  if (durationMs < config_.minRampDurationMs || durationMs > config_.maxRampDurationMs) {
    return CommandResult::RampDurationOutOfRange;
  }
  requestedDutyPermille_ = dutyPermille;
  if (activeMotorIndex_ != kAllMotors) {
    output_.stopAll();
    currentDutyPermille_ = 0U;
  }
  activeMotorIndex_ = kAllMotors;
  rampStartDutyPermille_ = currentDutyPermille_;
  rampStartMs_ = nowMs;
  rampDurationMs_ = durationMs;
  mode_ = ControllerMode::Ramping;
  lastCommandMs_ = nowMs;
  watchdogArmed_ = currentDutyPermille_ > 0U || dutyPermille > 0U;
  return CommandResult::Ok;
}

void ThreeMotorController::stop(const uint32_t nowMs)
{
  stopWithMode(ControllerMode::Stopped, nowMs);
}

void ThreeMotorController::keepAlive(const uint32_t nowMs)
{
  if (watchdogArmed_) {
    lastCommandMs_ = nowMs;
  }
}

void ThreeMotorController::update(const uint32_t nowMs)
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
  const int32_t delta = static_cast<int32_t>(requestedDutyPermille_) -
    static_cast<int32_t>(rampStartDutyPermille_);
  const int32_t interpolated = static_cast<int32_t>(rampStartDutyPermille_) +
    delta * static_cast<int32_t>(elapsedMs) / static_cast<int32_t>(rampDurationMs_);
  applyDuty(static_cast<uint16_t>(interpolated));
}

ControllerStatus ThreeMotorController::status(const uint32_t nowMs) const
{
  uint32_t remainingMs = 0UL;
  if (watchdogArmed_) {
    const uint32_t elapsedMs = nowMs - lastCommandMs_;
    remainingMs = elapsedMs >= config_.watchdogTimeoutMs
      ? 0UL : config_.watchdogTimeoutMs - elapsedMs;
  }
  return {
    mode_, requestedDutyPermille_, currentDutyPermille_, watchdogArmed_, remainingMs,
    activeMotorIndex_};
}

void ThreeMotorController::applyDuty(const uint16_t dutyPermille)
{
  if (dutyPermille == currentDutyPermille_) {
    return;
  }
  output_.setAllDutyPermille(dutyPermille);
  currentDutyPermille_ = dutyPermille;
}

void ThreeMotorController::stopWithMode(const ControllerMode mode, const uint32_t nowMs)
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
  activeMotorIndex_ = kAllMotors;
}

}  // namespace three_motor_test
