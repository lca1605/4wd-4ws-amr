#include "serial_commands.hpp"

#include <limits.h>
#include <stddef.h>
#include <string.h>

namespace front_steering_test {
namespace {

char *nextToken(char *&cursor)
{
  while (*cursor == ' ' || *cursor == '\t') ++cursor;
  if (*cursor == '\0') return nullptr;
  char *token = cursor;
  while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t') ++cursor;
  if (*cursor != '\0') { *cursor = '\0'; ++cursor; }
  return token;
}

SerialCommand invalidCommand(const ParseError error)
{
  return {SerialCommandType::Invalid, DriveSide::Rpwm, 0U, 0UL, 0UL, error};
}

bool parseUnsigned(const char *text, uint32_t &value)
{
  if (text == nullptr || *text == '\0') return false;
  uint32_t parsed = 0UL;
  while (*text != '\0') {
    if (*text < '0' || *text > '9') return false;
    const uint8_t digit = static_cast<uint8_t>(*text - '0');
    if (parsed > (UINT32_MAX - digit) / 10UL) return false;
    parsed = parsed * 10UL + digit;
    ++text;
  }
  value = parsed;
  return true;
}

}  // namespace

bool parsePercentToPermille(const char *text, uint16_t &dutyPermille)
{
  if (text == nullptr || *text < '0' || *text > '9') return false;
  uint16_t whole = 0U;
  while (*text >= '0' && *text <= '9') {
    if (whole > 100U) return false;
    whole = static_cast<uint16_t>(whole * 10U + (*text - '0'));
    ++text;
  }
  uint8_t decimal = 0U;
  if (*text == '.') {
    ++text;
    if (*text < '0' || *text > '9') return false;
    decimal = static_cast<uint8_t>(*text - '0');
    ++text;
  }
  if (*text != '\0' || whole > 100U || (whole == 100U && decimal != 0U)) return false;
  dutyPermille = static_cast<uint16_t>(whole * 10U + decimal);
  return true;
}

SerialCommand parseSerialCommand(char *line)
{
  if (line == nullptr) return invalidCommand(ParseError::Empty);
  char *cursor = line;
  char *command = nextToken(cursor);
  if (command == nullptr) return invalidCommand(ParseError::Empty);
  if (strcmp(command, "STOP") == 0 || strcmp(command, "STATUS") == 0 ||
      strcmp(command, "ZERO") == 0 || strcmp(command, "HELP") == 0) {
    if (nextToken(cursor) != nullptr) return invalidCommand(ParseError::ExtraArgument);
    const SerialCommandType type = strcmp(command, "STOP") == 0
      ? SerialCommandType::Stop : strcmp(command, "STATUS") == 0
        ? SerialCommandType::Status : strcmp(command, "ZERO") == 0
          ? SerialCommandType::Zero : SerialCommandType::Help;
    return {type, DriveSide::Rpwm, 0U, 0UL, 0UL, ParseError::None};
  }

  const bool isMove = strcmp(command, "MOVE") == 0;
  const bool isStep = strcmp(command, "STEP") == 0;
  if (!isMove && !isStep) return invalidCommand(ParseError::UnknownCommand);
  char *sideText = nextToken(cursor);
  char *valueText = nextToken(cursor);
  char *percentText = nextToken(cursor);
  if (sideText == nullptr || valueText == nullptr || percentText == nullptr)
    return invalidCommand(ParseError::MissingArgument);
  if (nextToken(cursor) != nullptr) return invalidCommand(ParseError::ExtraArgument);

  DriveSide side = DriveSide::Rpwm;
  if (strcmp(sideText, "R") == 0) side = DriveSide::Rpwm;
  else if (strcmp(sideText, "L") == 0) side = DriveSide::Lpwm;
  else return invalidCommand(ParseError::InvalidSide);

  uint32_t value = 0UL;
  uint16_t dutyPermille = 0U;
  if (!parseUnsigned(valueText, value))
    return invalidCommand(isMove ? ParseError::InvalidDuration : ParseError::InvalidSteps);
  if (!parsePercentToPermille(percentText, dutyPermille))
    return invalidCommand(ParseError::InvalidPercent);
  const uint32_t durationMs = isMove ? value : static_cast<uint32_t>(0U);
  const uint32_t steps = isStep ? value : static_cast<uint32_t>(0U);
  return {isMove ? SerialCommandType::Move : SerialCommandType::Step, side,
          dutyPermille, durationMs, steps, ParseError::None};
}

const char *parseErrorText(const ParseError error)
{
  switch (error) {
    case ParseError::None: return "NONE";
    case ParseError::Empty: return "EMPTY";
    case ParseError::UnknownCommand: return "UNKNOWN_COMMAND";
    case ParseError::MissingArgument: return "MISSING_ARGUMENT";
    case ParseError::ExtraArgument: return "EXTRA_ARGUMENT";
    case ParseError::InvalidSide: return "INVALID_SIDE";
    case ParseError::InvalidPercent: return "INVALID_PERCENT";
    case ParseError::InvalidDuration: return "INVALID_DURATION";
    case ParseError::InvalidSteps: return "INVALID_STEPS";
  }
  return "UNKNOWN_PARSE_ERROR";
}

}  // namespace front_steering_test
