#pragma once

#include <stdint.h>

namespace pwm_pin_test {

enum class CommandType : uint8_t {
  Invalid,
  SelectPin,
  Stop,
  Status,
  Help,
};

struct Command {
  CommandType type;
  uint8_t pin;
};

bool isSelectablePwmPin(uint8_t pin);
uint8_t dutyPermilleToPwm8Bit(uint16_t dutyPermille);
Command parseCommand(char *line);

}  // namespace pwm_pin_test
