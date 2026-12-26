#include "pwm_pin_test_logic.hpp"

#include <stdlib.h>
#include <string.h>

namespace pwm_pin_test {

bool isSelectablePwmPin(const uint8_t pin)
{
  return pin >= 2U && pin <= 13U;
}

uint8_t dutyPermilleToPwm8Bit(const uint16_t dutyPermille)
{
  const uint16_t boundedDuty = dutyPermille > 1000U ? 1000U : dutyPermille;
  return static_cast<uint8_t>(
    (static_cast<uint32_t>(boundedDuty) * 255UL + 500UL) / 1000UL);
}

Command parseCommand(char *line)
{
  if (line == nullptr) {
    return {CommandType::Invalid, 0U};
  }
  if (strcmp(line, "STOP") == 0) {
    return {CommandType::Stop, 0U};
  }
  if (strcmp(line, "STATUS") == 0) {
    return {CommandType::Status, 0U};
  }
  if (strcmp(line, "HELP") == 0) {
    return {CommandType::Help, 0U};
  }
  if (strncmp(line, "PIN ", 4U) != 0) {
    return {CommandType::Invalid, 0U};
  }

  char *end = nullptr;
  const long pin = strtol(line + 4, &end, 10);
  if (end == line + 4 || *end != '\0' || pin < 0L || pin > 255L ||
      !isSelectablePwmPin(static_cast<uint8_t>(pin))) {
    return {CommandType::Invalid, 0U};
  }
  return {CommandType::SelectPin, static_cast<uint8_t>(pin)};
}

}  // namespace pwm_pin_test
