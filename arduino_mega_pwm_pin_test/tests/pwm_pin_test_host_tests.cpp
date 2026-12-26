#include <cassert>
#include <cstring>

#include "pwm_pin_test_logic.hpp"

namespace {

pwm_pin_test::Command parse(const char *text)
{
  char buffer[32];
  std::strncpy(buffer, text, sizeof(buffer));
  buffer[sizeof(buffer) - 1U] = '\0';
  return pwm_pin_test::parseCommand(buffer);
}

}  // namespace

int main()
{
  using namespace pwm_pin_test;

  assert(!isSelectablePwmPin(0U));
  assert(!isSelectablePwmPin(1U));
  for (uint8_t pin = 2U; pin <= 13U; ++pin) {
    assert(isSelectablePwmPin(pin));
  }
  assert(!isSelectablePwmPin(14U));
  assert(dutyPermilleToPwm8Bit(0U) == 0U);
  assert(dutyPermilleToPwm8Bit(400U) == 102U);
  assert(dutyPermilleToPwm8Bit(1000U) == 255U);

  assert(parse("PIN 2").type == CommandType::SelectPin);
  assert(parse("PIN 13").pin == 13U);
  assert(parse("PIN 0").type == CommandType::Invalid);
  assert(parse("PIN 1").type == CommandType::Invalid);
  assert(parse("PIN 14").type == CommandType::Invalid);
  assert(parse("PIN nope").type == CommandType::Invalid);
  assert(parse("STOP").type == CommandType::Stop);
  assert(parse("STATUS").type == CommandType::Status);
  assert(parse("HELP").type == CommandType::Help);
  return 0;
}
