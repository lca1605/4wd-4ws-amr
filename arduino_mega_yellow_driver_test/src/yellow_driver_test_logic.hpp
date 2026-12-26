#pragma once

#include <stdint.h>

namespace yellow_driver_test {

constexpr uint16_t kMaxDutyPermille = 500U;
constexpr uint16_t kTimerTop = 249U;

inline bool isDutyValid(const uint16_t dutyPermille)
{
  return dutyPermille <= kMaxDutyPermille;
}

inline uint8_t dutyToCompare(const uint16_t dutyPermille)
{
  if (dutyPermille == 0U) return 0U;
  if (dutyPermille >= 1000U) return kTimerTop;
  return static_cast<uint8_t>((static_cast<uint32_t>(dutyPermille) * (kTimerTop + 1U) + 999U) / 1000U - 1U);
}

inline bool parsePercent(const char *text, uint16_t &dutyPermille)
{
  if (text == nullptr || *text < '0' || *text > '9') return false;
  uint16_t whole = 0U;
  while (*text >= '0' && *text <= '9') {
    whole = static_cast<uint16_t>(whole * 10U + (*text++ - '0'));
    if (whole > 50U) return false;
  }
  uint8_t decimal = 0U;
  if (*text == '.') {
    ++text;
    if (*text < '0' || *text > '9') return false;
    decimal = static_cast<uint8_t>(*text++ - '0');
  }
  if (*text != '\0') return false;
  dutyPermille = static_cast<uint16_t>(whole * 10U + decimal);
  return isDutyValid(dutyPermille);
}

}  // namespace yellow_driver_test
