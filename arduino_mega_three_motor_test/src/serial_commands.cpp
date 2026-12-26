#include "serial_commands.hpp"

#include <limits.h>
#include <stddef.h>
#include <string.h>

namespace three_motor_test {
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
    *cursor++ = '\0';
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
  return {SerialCommandType::Invalid, 0U, 0UL, kAllMotorPins, error};
}

bool parseMotorPin(const char *text, uint8_t &pin)
{
  if (text == nullptr || text[0] != 'D' || text[1] < '0' || text[1] > '9') {
    return false;
  }
  uint16_t value = 0U;
  for (text += 1; *text != '\0'; ++text) {
    if (*text < '0' || *text > '9') return false;
    value = static_cast<uint16_t>(value * 10U + (*text - '0'));
    if (value > 255U) return false;
  }
  pin = static_cast<uint8_t>(value);
  return true;
}

}  // namespace

bool parsePercentToPermille(const char *text, uint16_t &dutyPermille)
{
  if (text == nullptr || *text < '0' || *text > '9') {
    return false;
  }
  uint16_t whole = 0U;
  while (*text >= '0' && *text <= '9') {
    if (whole > 100U) {
      return false;
    }
    whole = static_cast<uint16_t>(whole * 10U + (*text - '0'));
    ++text;
  }
  uint8_t decimal = 0U;
  if (*text == '.') {
    ++text;
    if (*text < '0' || *text > '9') {
      return false;
    }
    decimal = static_cast<uint8_t>(*text++ - '0');
  }
  if (*text != '\0' || whole > 100U) {
    return false;
  }
  dutyPermille = static_cast<uint16_t>(whole * 10U + decimal);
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

  SerialCommandType simpleType = SerialCommandType::Invalid;
  if (strcmp(command, "STOP") == 0) simpleType = SerialCommandType::Stop;
  if (strcmp(command, "STATUS") == 0) simpleType = SerialCommandType::Status;
  if (strcmp(command, "HELP") == 0) simpleType = SerialCommandType::Help;
  if (strcmp(command, "KEEPALIVE") == 0) simpleType = SerialCommandType::KeepAlive;
  if (simpleType != SerialCommandType::Invalid) {
    if (nextToken(cursor) != nullptr) {
      return errorCommand(ParseError::ExtraArgument);
    }
    return {simpleType, 0U, 0UL, kAllMotorPins, ParseError::None};
  }

  if (strcmp(command, "RUN") == 0) {
    char *firstArgument = nextToken(cursor);
    if (firstArgument == nullptr) return errorCommand(ParseError::MissingArgument);
    char *secondArgument = nextToken(cursor);
    char *percent = firstArgument;
    uint8_t motorPin = kAllMotorPins;
    if (firstArgument[0] == 'D') {
      if (!parseMotorPin(firstArgument, motorPin)) return errorCommand(ParseError::InvalidMotorPin);
      if (secondArgument == nullptr) return errorCommand(ParseError::MissingArgument);
      percent = secondArgument;
    } else if (secondArgument != nullptr) {
      return errorCommand(ParseError::ExtraArgument);
    }
    if (nextToken(cursor) != nullptr) return errorCommand(ParseError::ExtraArgument);
    uint16_t duty = 0U;
    if (!parsePercentToPermille(percent, duty)) return errorCommand(ParseError::InvalidPercent);
    return {SerialCommandType::Run, duty, 0UL, motorPin, ParseError::None};
  }

  if (strcmp(command, "RAMP") == 0) {
    char *percent = nextToken(cursor);
    char *duration = nextToken(cursor);
    if (percent == nullptr || duration == nullptr) return errorCommand(ParseError::MissingArgument);
    if (nextToken(cursor) != nullptr) return errorCommand(ParseError::ExtraArgument);
    uint16_t duty = 0U;
    uint32_t durationMs = 0UL;
    if (!parsePercentToPermille(percent, duty)) return errorCommand(ParseError::InvalidPercent);
    if (!parseDuration(duration, durationMs)) return errorCommand(ParseError::InvalidDuration);
    return {SerialCommandType::Ramp, duty, durationMs, kAllMotorPins, ParseError::None};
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
    case ParseError::InvalidMotorPin: return "INVALID_MOTOR_PIN";
    case ParseError::InvalidPercent: return "INVALID_PERCENT";
    case ParseError::InvalidDuration: return "INVALID_DURATION";
  }
  return "UNKNOWN_PARSE_ERROR";
}

}  // namespace three_motor_test
