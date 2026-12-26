#include <cassert>
#include <cstring>

#include "serial_commands.hpp"
#include "three_motor_controller.hpp"
#include "three_motor_test_config.hpp"

namespace {

class FakeOutput : public three_motor_test::MotorOutput {
 public:
  void beginSafe() override { beganSafe = true; duty = 0U; activeMotor = three_motor_test::kAllMotors; }
  void setAllDutyPermille(const uint16_t value) override
  {
    duty = value;
    activeMotor = three_motor_test::kAllMotors;
  }
  void setOnlyMotorDutyPermille(const uint8_t motorIndex, const uint16_t value) override
  {
    duty = value;
    activeMotor = motorIndex;
  }
  void stopAll() override
  {
    duty = 0U;
    activeMotor = three_motor_test::kAllMotors;
    ++stopCount;
  }

  bool beganSafe = false;
  uint16_t duty = 0U;
  uint8_t activeMotor = three_motor_test::kAllMotors;
  unsigned int stopCount = 0U;
};

three_motor_test::SerialCommand parse(const char *text)
{
  char buffer[80];
  std::strncpy(buffer, text, sizeof(buffer));
  buffer[sizeof(buffer) - 1U] = '\0';
  return three_motor_test::parseSerialCommand(buffer);
}

}  // namespace

int main()
{
  using namespace three_motor_test;

  assert(kMotorCount == 3U);
  assert(kMotorConfigs[0].pwmPin == 5U && kMotorConfigs[0].speedPulsePin == 62U);
  assert(kMotorConfigs[1].pwmPin == 2U && kMotorConfigs[1].speedPulsePin == 65U);
  assert(kMotorConfigs[2].pwmPin == 3U && kMotorConfigs[2].speedPulsePin == 68U);
  assert(!kUseInternalSpeedPullup);

  assert(dutyPermilleToCompare(0U, 1999U) == 0U);
  assert(dutyPermilleToCompare(1U, 1999U) == 1U);
  assert(dutyPermilleToCompare(400U, 1999U) == 799U);
  assert(dutyPermilleToCompare(500U, 1999U) == 999U);
  assert(isDutyValid(500U, kMaxDutyPermille));
  assert(!isDutyValid(501U, kMaxDutyPermille));

  uint16_t duty = 0U;
  assert(parsePercentToPermille("20.5", duty) && duty == 205U);
  assert(parsePercentToPermille("50", duty) && duty == 500U);
  assert(!parsePercentToPermille("20.55", duty));
  assert(!parsePercentToPermille("-1", duty));

  SerialCommand command = parse("RUN 20.5");
  assert(command.type == SerialCommandType::Run && command.dutyPermille == 205U);
  assert(command.motorPwmPin == kAllMotorPins);
  command = parse("RUN D5 20.5");
  assert(command.type == SerialCommandType::Run && command.dutyPermille == 205U);
  assert(command.motorPwmPin == 5U);
  assert(parse("RUN D6 20").motorPwmPin == 6U);
  assert(parse("RUN DX 20").error == ParseError::InvalidMotorPin);
  command = parse("RAMP 50.0 10000");
  assert(command.type == SerialCommandType::Ramp && command.durationMs == 10000UL);
  assert(parse("STOP").type == SerialCommandType::Stop);
  assert(parse("STATUS").type == SerialCommandType::Status);
  assert(parse("KEEPALIVE").type == SerialCommandType::KeepAlive);
  assert(parse("HELP").type == SerialCommandType::Help);
  assert(parse("RUN").error == ParseError::MissingArgument);
  assert(parse("STOP now").error == ParseError::ExtraArgument);

  FakeOutput output;
  const ControllerConfig config = {500U, 10000UL, 100UL, 60000UL};
  ThreeMotorController controller(output, config);
  controller.begin(0UL);
  assert(output.beganSafe && output.duty == 0U);
  assert(controller.run(501U, 1UL) == CommandResult::DutyOutOfRange);
  assert(controller.runMotor(3U, 100U, 1UL) == CommandResult::MotorNotFound);
  assert(controller.runMotor(1U, 205U, 50UL) == CommandResult::Ok);
  assert(output.duty == 205U && output.activeMotor == 1U);
  ControllerStatus status = controller.status(50UL);
  assert(status.activeMotorIndex == 1U && status.currentDutyPermille == 205U);
  assert(controller.run(205U, 75UL) == CommandResult::Ok);
  assert(output.duty == 205U && output.activeMotor == kAllMotors);
  assert(controller.run(100U, 100UL) == CommandResult::Ok && output.duty == 100U);
  assert(output.activeMotor == kAllMotors);
  assert(controller.ramp(500U, 10000UL, 200UL) == CommandResult::Ok);
  controller.update(5200UL);
  assert(output.duty == 300U);
  controller.keepAlive(5200UL);
  controller.update(10200UL);
  assert(output.duty == 500U);

  controller.keepAlive(11000UL);
  controller.update(20999UL);
  assert(output.duty == 500U);
  controller.update(21000UL);
  assert(output.duty == 0U);
  assert(controller.status(21000UL).mode == ControllerMode::WatchdogStopped);
  assert(!controller.status(21000UL).watchdogArmed);

  return 0;
}
