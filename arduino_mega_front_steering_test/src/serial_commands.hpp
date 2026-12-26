#pragma once

#include <stdint.h>
#include "front_steering_controller.hpp"

namespace front_steering_test {

enum class SerialCommandType : uint8_t { Move, Step, Stop, Status, Zero, Help, Invalid };
enum class ParseError : uint8_t {
  None, Empty, UnknownCommand, MissingArgument, ExtraArgument, InvalidSide,
  InvalidPercent, InvalidDuration, InvalidSteps,
};

struct SerialCommand {
  SerialCommandType type;
  DriveSide side;
  uint16_t dutyPermille;
  uint32_t durationMs;
  uint32_t steps;
  ParseError error;
};

bool parsePercentToPermille(const char *text, uint16_t &dutyPermille);
SerialCommand parseSerialCommand(char *line);
const char *parseErrorText(ParseError error);

}  // namespace front_steering_test
