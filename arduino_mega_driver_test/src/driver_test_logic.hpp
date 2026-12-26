#pragma once

#include <stdint.h>

namespace driver_test_logic {

inline uint8_t dutyPermilleToCompare(uint16_t dutyPermille, uint8_t timerTop)
{
  if (dutyPermille == 0) {
    return 0;
  }
  if (dutyPermille >= 1000) {
    return timerTop;
  }
  const uint32_t timerCounts = static_cast<uint32_t>(timerTop) + 1U;
  return static_cast<uint8_t>((static_cast<uint32_t>(dutyPermille) * timerCounts) / 1000U);
}

inline uint16_t rampToward(uint16_t current, uint16_t target, uint16_t step)
{
  if (current < target) {
    const uint16_t remaining = target - current;
    return current + ((remaining < step) ? remaining : step);
  }
  if (current > target) {
    const uint16_t remaining = current - target;
    return current - ((remaining < step) ? remaining : step);
  }
  return current;
}

}  // namespace driver_test_logic
