#pragma once

#include <stdint.h>

namespace four_motor_test {

enum class SerialCommandType : uint8_t {
  Invalid,
  Run,
  Ramp,
  Stop,
  Status,
  Help,
};

enum class ParseError : uint8_t {
  None,
  Empty,
  UnknownCommand,
  MissingArgument,
  ExtraArgument,
  InvalidPercent,
  InvalidDuration,
};

struct SerialCommand {
  SerialCommandType type;
  uint16_t dutyPermille;
  uint32_t durationMs;
  ParseError error;
};

bool parsePercentToPermille(const char *text, uint16_t &dutyPermille);
SerialCommand parseSerialCommand(char *line);
const char *parseErrorText(ParseError error);

}  // namespace four_motor_test
