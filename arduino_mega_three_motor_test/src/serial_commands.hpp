#pragma once

#include <stdint.h>

namespace three_motor_test {

constexpr uint8_t kAllMotorPins = 0xFFU;

enum class SerialCommandType : uint8_t { Invalid, Run, Ramp, Stop, Status, Help, KeepAlive };
enum class ParseError : uint8_t {
  None, Empty, UnknownCommand, MissingArgument, ExtraArgument, InvalidMotorPin,
  InvalidPercent, InvalidDuration
};

struct SerialCommand {
  SerialCommandType type;
  uint16_t dutyPermille;
  uint32_t durationMs;
  uint8_t motorPwmPin;
  ParseError error;
};

bool parsePercentToPermille(const char *text, uint16_t &dutyPermille);
SerialCommand parseSerialCommand(char *line);
const char *parseErrorText(ParseError error);

}  // namespace three_motor_test
