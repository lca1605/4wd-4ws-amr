#include "serial_commands.hpp"

#include <limits.h>
#include <stddef.h>
#include <string.h>

namespace four_motor_test {
namespace {

char *nextToken(char *&cursor)
{
  while (*cursor == ' ' || *cursor == '\t') {
    ++cursor;
  }
  if (*cursor == '\0') {
    return nullptr;
  }
  char *token = cursor;
  while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t') {
    ++cursor;
  }
  if (*cursor != '\0') {
    *cursor = '\0';
    ++cursor;
  }
  return token;
}

bool parseDuration(const char *text, uint32_t &durationMs)
{
  if (text == nullptr || *text == '\0') {
    return false;
  }
  uint32_t value = 0UL;
  while (*text != '\0') {
    if (*text < '0' || *text > '9') {
      return false;
    }
    const uint8_t digit = static_cast<uint8_t>(*text - '0');
    if (value > (UINT32_MAX - digit) / 10UL) {
      return false;
    }
    value = value * 10UL + digit;
    ++text;
  }
  durationMs = value;
  return true;
}

SerialCommand errorCommand(const ParseError error)
{
  return {SerialCommandType::Invalid, 0U, 0UL, error};
}

}  // namespace

bool parsePercentToPermille(const char *text, uint16_t &dutyPermille)
{
  if (text == nullptr || *text < '0' || *text > '9') {
    return false;
  }
  uint16_t wholePercent = 0U;
  while (*text >= '0' && *text <= '9') {
    if (wholePercent > 100U) {
      return false;
    }
    wholePercent = static_cast<uint16_t>(wholePercent * 10U + (*text - '0'));
    ++text;
  }

  uint8_t decimal = 0U;
  if (*text == '.') {
    ++text;
    if (*text < '0' || *text > '9') {
      return false;
    }
    decimal = static_cast<uint8_t>(*text - '0');
    ++text;
  }
  if (*text != '\0' || wholePercent > 100U) {
    return false;
  }
  dutyPermille = static_cast<uint16_t>(wholePercent * 10U + decimal);
  return true;
}

SerialCommand parseSerialCommand(char *line)
{
  if (line == nullptr) {
    return errorCommand(ParseError::Empty);
  }
  char *cursor = line;
  char *command = nextToken(cursor);
  if (command == nullptr) {
    return errorCommand(ParseError::Empty);
  }

  if (strcmp(command, "STOP") == 0 || strcmp(command, "STATUS") == 0 ||
      strcmp(command, "HELP") == 0) {
    if (nextToken(cursor) != nullptr) {
      return errorCommand(ParseError::ExtraArgument);
    }
    const SerialCommandType type = strcmp(command, "STOP") == 0
      ? SerialCommandType::Stop
      : (strcmp(command, "STATUS") == 0 ? SerialCommandType::Status : SerialCommandType::Help);
    return {type, 0U, 0UL, ParseError::None};
  }

  if (strcmp(command, "RUN") == 0) {
    char *percent = nextToken(cursor);
    if (percent == nullptr) {
      return errorCommand(ParseError::MissingArgument);
    }
    if (nextToken(cursor) != nullptr) {
      return errorCommand(ParseError::ExtraArgument);
    }
    uint16_t dutyPermille = 0U;
    if (!parsePercentToPermille(percent, dutyPermille)) {
      return errorCommand(ParseError::InvalidPercent);
    }
    return {SerialCommandType::Run, dutyPermille, 0UL, ParseError::None};
  }

  if (strcmp(command, "RAMP") == 0) {
    char *percent = nextToken(cursor);
    char *duration = nextToken(cursor);
    if (percent == nullptr || duration == nullptr) {
      return errorCommand(ParseError::MissingArgument);
    }
    if (nextToken(cursor) != nullptr) {
      return errorCommand(ParseError::ExtraArgument);
    }
    uint16_t dutyPermille = 0U;
    uint32_t durationMs = 0UL;
    if (!parsePercentToPermille(percent, dutyPermille)) {
      return errorCommand(ParseError::InvalidPercent);
    }
    if (!parseDuration(duration, durationMs)) {
      return errorCommand(ParseError::InvalidDuration);
    }
    return {SerialCommandType::Ramp, dutyPermille, durationMs, ParseError::None};
  }

  return errorCommand(ParseError::UnknownCommand);
}

const char *parseErrorText(const ParseError error)
{
  switch (error) {
    case ParseError::None: return "NONE";
    case ParseError::Empty: return "EMPTY";
    case ParseError::UnknownCommand: return "UNKNOWN_COMMAND";
    case ParseError::MissingArgument: return "MISSING_ARGUMENT";
    case ParseError::ExtraArgument: return "EXTRA_ARGUMENT";
    case ParseError::InvalidPercent: return "INVALID_PERCENT";
    case ParseError::InvalidDuration: return "INVALID_DURATION";
  }
  return "UNKNOWN_PARSE_ERROR";
}

}  // namespace four_motor_test
