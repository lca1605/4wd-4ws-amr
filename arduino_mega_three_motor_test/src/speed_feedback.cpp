#include "speed_feedback.hpp"

#include <Arduino.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

#include "three_motor_test_config.hpp"

namespace three_motor_test {
namespace {

constexpr uint8_t kPortMasks[kMotorCount] = {_BV(PK0), _BV(PK3), _BV(PK6)};
volatile uint32_t pulseCounts[kMotorCount] = {0UL, 0UL, 0UL};
volatile uint8_t previousPortK = 0U;
uint32_t sampledPulseCounts[kMotorCount] = {0UL, 0UL, 0UL};
uint32_t frequenciesMilliHz[kMotorCount] = {0UL, 0UL, 0UL};
uint32_t lastSampleMs = 0UL;

}  // namespace

void beginSpeedFeedback(const uint32_t nowMs)
{
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    pinMode(kMotorConfigs[index].speedPulsePin, kUseInternalSpeedPullup ? INPUT_PULLUP : INPUT);
  }
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    previousPortK = PINK;
    for (uint8_t index = 0U; index < kMotorCount; ++index) {
      pulseCounts[index] = 0UL;
    }
  }
  PCIFR = _BV(PCIF2);
  PCMSK2 |= _BV(PCINT16) | _BV(PCINT19) | _BV(PCINT22);
  PCICR |= _BV(PCIE2);
  lastSampleMs = nowMs;
}

void onSpeedPulsePortChange()
{
  const uint8_t currentPortK = PINK;
  const uint8_t rising = static_cast<uint8_t>(currentPortK & ~previousPortK);
  previousPortK = currentPortK;
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    if ((rising & kPortMasks[index]) != 0U) {
      ++pulseCounts[index];
    }
  }
}

void updateSpeedFeedback(const uint32_t nowMs)
{
  const uint32_t elapsedMs = nowMs - lastSampleMs;
  if (elapsedMs < kSpeedSamplePeriodMs) {
    return;
  }
  uint32_t currentCounts[kMotorCount];
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    for (uint8_t index = 0U; index < kMotorCount; ++index) {
      currentCounts[index] = pulseCounts[index];
    }
  }
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    const uint32_t delta = currentCounts[index] - sampledPulseCounts[index];
    frequenciesMilliHz[index] = delta * 1000000UL / elapsedMs;
    sampledPulseCounts[index] = currentCounts[index];
  }
  lastSampleMs = nowMs;
}

SpeedFeedbackStatus getSpeedFeedback(const uint8_t motorIndex)
{
  if (motorIndex >= kMotorCount) {
    return {0UL, 0UL, false};
  }
  uint32_t total = 0UL;
  uint8_t portK = 0U;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    total = pulseCounts[motorIndex];
    portK = PINK;
  }
  return {total, frequenciesMilliHz[motorIndex], (portK & kPortMasks[motorIndex]) != 0U};
}

}  // namespace three_motor_test

ISR(PCINT2_vect)
{
  three_motor_test::onSpeedPulsePortChange();
}
