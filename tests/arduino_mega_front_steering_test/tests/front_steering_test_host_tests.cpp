#include <cstdlib>
#include <iostream>

#include "front_steering_controller.hpp"
#include "serial_commands.hpp"

using namespace front_steering_test;

namespace {

class FakeOutput final : public SteeringOutput {
 public:
  void beginSafe() override { beganSafe = true; }
  void drive(const DriveSide value, const uint8_t pwm) override
  {
    side = value;
    pwmValue = pwm;
    active = true;
  }
  void stop() override { active = false; pwmValue = 0U; }

  bool beganSafe = false;
  bool active = false;
  DriveSide side = DriveSide::Rpwm;
  uint8_t pwmValue = 0U;
};

void require(const bool condition, const char *message)
{
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

void testSafeBootAndTimedStop()
{
  FakeOutput output;
  FrontSteeringController controller(output, {1000U});
  controller.begin(0UL);
  require(output.beganSafe && !output.active, "boot phải safe");
  require(controller.move(DriveSide::Rpwm, 1000U, 200UL, 10UL) == CommandResult::Ok,
          "cho phép duty 100%");
  controller.update(209UL, 0L);
  require(output.active, "không dừng sớm");
  controller.update(210UL, 0L);
  require(!output.active, "MOVE phải dừng đúng thời gian");
}

void testStepMovement()
{
  FakeOutput output;
  FrontSteeringController controller(output, {1000U});
  controller.begin(0UL);
  require(controller.moveSteps(DriveSide::Lpwm, 500U, 20UL, 10UL, 100L) ==
            CommandResult::Ok,
          "STEP hợp lệ");
  controller.update(100000UL, 119L);
  require(output.active, "STEP không tự timeout");
  controller.update(100001UL, 80L);
  require(!output.active, "STEP dừng theo độ lớn encoder delta");
  require(controller.moveSteps(DriveSide::Rpwm, 500U, 0UL, 0UL, 0L) ==
            CommandResult::StepsOutOfRange,
          "từ chối STEP bằng 0");
}

void testValidationAndConversion()
{
  FakeOutput output;
  FrontSteeringController controller(output, {1000U});
  controller.begin(0UL);
  require(controller.move(DriveSide::Lpwm, 1001U, 100UL, 0UL) ==
            CommandResult::DutyOutOfRange,
          "từ chối duty trên 100%");
  require(controller.move(DriveSide::Lpwm, 100U, 0UL, 0UL) ==
            CommandResult::DurationOutOfRange,
          "thời gian phải dương");
  require(dutyPermilleToPwm8Bit(1000U) == 255U, "100% phải là PWM 255");
}

void testParser()
{
  char move[] = "MOVE L 300 12.5";
  const SerialCommand moveCommand = parseSerialCommand(move);
  require(moveCommand.type == SerialCommandType::Move &&
            moveCommand.durationMs == 300UL && moveCommand.dutyPermille == 125U,
          "parse MOVE");
  char step[] = "STEP R 250 40.0";
  const SerialCommand stepCommand = parseSerialCommand(step);
  require(stepCommand.type == SerialCommandType::Step && stepCommand.steps == 250UL &&
            stepCommand.dutyPermille == 400U,
          "parse STEP");
  char invalid[] = "STEP X 10 20";
  require(parseSerialCommand(invalid).error == ParseError::InvalidSide,
          "từ chối side sai");
  char stop[] = "STOP";
  require(parseSerialCommand(stop).type == SerialCommandType::Stop, "parse STOP");
}

}  // namespace

int main()
{
  testSafeBootAndTimedStop();
  testStepMovement();
  testValidationAndConversion();
  testParser();
  std::cout << "PASS: front steering host tests\n";
  return 0;
}
