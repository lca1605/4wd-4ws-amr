#include <cassert>
#include <cstring>

#include "four_motor_controller.hpp"
#include "four_motor_test_config.hpp"
#include "serial_commands.hpp"

namespace {

class FakeMotorOutput : public four_motor_test::MotorOutput {
 public:
  void beginSafe() override
  {
    beganSafe = true;
    dutyPermille = 0U;
  }

  void setAllDutyPermille(const uint16_t duty) override
  {
    dutyPermille = duty;
    ++writeCount;
  }

  void stopAll() override
  {
    dutyPermille = 0U;
    ++stopCount;
  }

  bool beganSafe = false;
  uint16_t dutyPermille = 0U;
  unsigned int writeCount = 0U;
  unsigned int stopCount = 0U;
};

four_motor_test::SerialCommand parse(const char *text)
{
  char buffer[80];
  std::strncpy(buffer, text, sizeof(buffer));
  buffer[sizeof(buffer) - 1U] = '\0';
  return four_motor_test::parseSerialCommand(buffer);
}

}  // namespace

int main()
{
  using namespace four_motor_test;

  assert(kHardwareConfigurationConfirmed);
  assert(kAutoRunOnBoot);
  assert(kAutoRunDutyPermille == 520U);
  assert(!kMotorConfigs[0].enabled && kMotorConfigs[0].pwmPin == 5U);
  assert(kMotorConfigs[1].enabled && kMotorConfigs[1].pwmPin == 9U);
  assert(!kMotorConfigs[2].enabled && kMotorConfigs[2].pwmPin == 7U);
  assert(!kMotorConfigs[3].enabled && kMotorConfigs[3].pwmPin == 8U);

  assert(dutyPermilleToCompare(0U, 1999U) == 0U);
  assert(dutyPermilleToCompare(1U, 1999U) == 1U);
  assert(dutyPermilleToCompare(205U, 1999U) == 409U);
  assert(dutyPermilleToCompare(500U, 1999U) == 999U);
  assert(dutyPermilleToCompare(800U, 1999U) == 1599U);
  assert(dutyPermilleToCompare(1000U, 1999U) == 1999U);
  assert(dutyPermilleToPwm8Bit(0U) == 0U);
  assert(dutyPermilleToPwm8Bit(400U) == 102U);
  assert(dutyPermilleToPwm8Bit(540U) == 138U);
  assert(dutyPermilleToPwm8Bit(520U) == 133U);
  assert(dutyPermilleToPwm8Bit(800U) == 204U);
  assert(dutyPermilleToPwm8Bit(1000U) == 255U);
  assert(clampDutyPermille(501U, 500U) == 500U);
  assert(isDutyValid(500U, 500U));
  assert(!isDutyValid(501U, 500U));
  assert(isDutyValid(800U, 800U));
  assert(!isDutyValid(801U, 800U));

  uint16_t dutyPermille = 0U;
  assert(parsePercentToPermille("20.5", dutyPermille) && dutyPermille == 205U);
  assert(parsePercentToPermille("50", dutyPermille) && dutyPermille == 500U);
  assert(!parsePercentToPermille("20.55", dutyPermille));
  assert(!parsePercentToPermille("-1.0", dutyPermille));

  SerialCommand command = parse("RUN 20.5");
  assert(command.type == SerialCommandType::Run && command.dutyPermille == 205U);
  command = parse("RAMP 50.0 10000");
  assert(command.type == SerialCommandType::Ramp);
  assert(command.dutyPermille == 500U && command.durationMs == 10000UL);
  assert(parse("STOP").type == SerialCommandType::Stop);
  assert(parse("STATUS").type == SerialCommandType::Status);
  assert(parse("HELP").type == SerialCommandType::Help);
  assert(parse("RUN").error == ParseError::MissingArgument);
  assert(parse("RAMP 20.0 nope").error == ParseError::InvalidDuration);
  assert(parse("STOP now").error == ParseError::ExtraArgument);
  assert(parse("GO 10.0").error == ParseError::UnknownCommand);

  FakeMotorOutput output;
  const ControllerConfig config = {500U, 15000UL, 100UL, 10000UL, true};
  FourMotorController controller(output, config);
  controller.begin(0UL);
  assert(output.beganSafe && output.dutyPermille == 0U);
  assert(controller.run(501U, 10UL) == CommandResult::DutyOutOfRange);
  assert(controller.run(100U, 100UL) == CommandResult::Ok);
  assert(output.dutyPermille == 100U);
  assert(controller.ramp(500U, 10000UL, 200UL) == CommandResult::Ok);
  controller.update(5200UL);
  assert(output.dutyPermille == 300U);
  assert(controller.status(5200UL).mode == ControllerMode::Ramping);
  controller.update(10200UL);
  assert(output.dutyPermille == 500U);
  assert(controller.status(10200UL).mode == ControllerMode::Running);

  controller.keepAlive(11000UL);
  controller.update(25999UL);
  assert(output.dutyPermille == 500U);
  controller.update(26000UL);
  assert(output.dutyPermille == 0U);
  assert(controller.status(26000UL).mode == ControllerMode::WatchdogStopped);
  assert(!controller.status(26000UL).watchdogArmed);

  FakeMotorOutput lockedOutput;
  const ControllerConfig lockedConfig = {500U, 15000UL, 100UL, 10000UL, false};
  FourMotorController lockedController(lockedOutput, lockedConfig);
  lockedController.begin(0UL);
  assert(lockedController.run(100U, 1UL) == CommandResult::HardwareNotConfirmed);
  assert(lockedController.ramp(100U, 1000UL, 1UL) == CommandResult::HardwareNotConfirmed);
  assert(lockedOutput.dutyPermille == 0U);

  return 0;
}
