#include "src/front_steering_controller.hpp"
#include "src/front_steering_output.hpp"
#include "src/front_steering_test_config.hpp"
#include "src/serial_commands.hpp"

namespace {

using namespace front_steering_test;

FrontSteeringOutput steeringOutput;
const ControllerConfig controllerConfig = {kMaxDutyPermille};
FrontSteeringController steeringController(steeringOutput, controllerConfig);

volatile int32_t encoderCount = 0;
volatile uint8_t previousEncoderState = 0U;
char lineBuffer[kLineCapacity];
uint8_t lineLength = 0U;
bool discardingLongLine = false;

void updateEncoder()
{
  const uint8_t currentState = static_cast<uint8_t>(
    (digitalRead(kEncoderC1Pin) == HIGH ? 2U : 0U) |
    (digitalRead(kEncoderC2Pin) == HIGH ? 1U : 0U));
  const uint8_t transition = static_cast<uint8_t>((previousEncoderState << 2U) | currentState);
  static const int8_t kQuadratureDelta[16] = {
    0, 1, -1, 0, -1, 0, 0, 1, 1, 0, 0, -1, 0, -1, 1, 0};
  encoderCount += kQuadratureDelta[transition];
  previousEncoderState = currentState;
}

int32_t readEncoderCount()
{
  noInterrupts();
  const int32_t value = encoderCount;
  interrupts();
  return value;
}

void zeroEncoderCount()
{
  noInterrupts();
  encoderCount = 0;
  interrupts();
}

void printHelp()
{
  Serial.println(F("HELP,MOVE <R|L> <duration_ms> <0.1..100.0_percent>|STEP <R|L> <steps> <0.1..100.0_percent>|STOP|STATUS|ZERO|HELP"));
}

void printStatus()
{
  const int32_t currentEncoderCount = readEncoderCount();
  const ControllerStatus status = steeringController.status(millis(), currentEncoderCount);
  Serial.print(F("STATUS,mode="));
  Serial.print(status.mode == ControllerMode::MovingTimed
    ? F("MOVING_TIMED")
    : status.mode == ControllerMode::MovingSteps ? F("MOVING_STEPS") : F("STOPPED"));
  Serial.print(F(",side="));
  Serial.print(status.side == DriveSide::Rpwm ? F("RPWM") : F("LPWM"));
  Serial.print(F(",duty_percent="));
  Serial.print(status.dutyPermille / 10U);
  Serial.print('.');
  Serial.print(status.dutyPermille % 10U);
  Serial.print(F(",remaining_ms="));
  Serial.print(status.remainingMs);
  Serial.print(F(",encoder_count="));
  Serial.print(currentEncoderCount);
  Serial.print(F(",target_steps="));
  Serial.print(status.targetSteps);
  Serial.print(F(",moved_steps="));
  Serial.print(status.movedSteps);
  Serial.println(F(",current_sense=DISCONNECTED"));
}

void handleCommand(char *line)
{
  const SerialCommand command = parseSerialCommand(line);
  if (command.type == SerialCommandType::Invalid) {
    Serial.print(F("ERR,"));
    Serial.println(parseErrorText(command.error));
    return;
  }
  if (command.type == SerialCommandType::Move) {
    const CommandResult result = steeringController.move(
      command.side, command.dutyPermille, command.durationMs, millis());
    if (result == CommandResult::DutyOutOfRange) {
      Serial.println(F("ERR,DUTY_OUT_OF_RANGE,0.1,100.0"));
    } else if (result == CommandResult::DurationOutOfRange) {
      Serial.println(F("ERR,DURATION_MUST_BE_POSITIVE"));
    } else {
      Serial.println(F("OK,MOVING_AUTO_STOP_ARMED"));
    }
    return;
  }
  if (command.type == SerialCommandType::Step) {
    const CommandResult result = steeringController.moveSteps(
      command.side, command.dutyPermille, command.steps, millis(), readEncoderCount());
    if (result == CommandResult::DutyOutOfRange) {
      Serial.println(F("ERR,DUTY_OUT_OF_RANGE,0.1,100.0"));
    } else if (result == CommandResult::StepsOutOfRange) {
      Serial.println(F("ERR,STEPS_MUST_BE_POSITIVE"));
    } else {
      Serial.println(F("OK,MOVING_UNTIL_ENCODER_TARGET"));
    }
    return;
  }
  if (command.type == SerialCommandType::Stop) {
    steeringController.stop(millis());
    Serial.println(F("OK,STOP"));
  } else if (command.type == SerialCommandType::Status) {
    printStatus();
  } else if (command.type == SerialCommandType::Zero) {
    zeroEncoderCount();
    Serial.println(F("OK,ENCODER_ZERO"));
  } else if (command.type == SerialCommandType::Help) {
    printHelp();
  }
}

void receiveSerial()
{
  while (Serial.available() > 0) {
    const char received = static_cast<char>(Serial.read());
    if (received == '\r') {
      continue;
    }
    if (received == '\n') {
      if (!discardingLongLine && lineLength > 0U) {
        lineBuffer[lineLength] = '\0';
        handleCommand(lineBuffer);
      }
      lineLength = 0U;
      discardingLongLine = false;
      continue;
    }
    if (discardingLongLine) {
      continue;
    }
    if (lineLength + 1U >= kLineCapacity) {
      lineLength = 0U;
      discardingLongLine = true;
      steeringController.stop(millis());
      Serial.println(F("ERR,LINE_TOO_LONG,STOPPED"));
      continue;
    }
    lineBuffer[lineLength++] = received;
  }
}

}  // namespace

void setup()
{
  steeringController.begin(millis());
  pinMode(front_steering_test::kEncoderC1Pin, INPUT_PULLUP);
  pinMode(front_steering_test::kEncoderC2Pin, INPUT_PULLUP);
  previousEncoderState = static_cast<uint8_t>(
    (digitalRead(front_steering_test::kEncoderC1Pin) == HIGH ? 2U : 0U) |
    (digitalRead(front_steering_test::kEncoderC2Pin) == HIGH ? 1U : 0U));
  attachInterrupt(digitalPinToInterrupt(front_steering_test::kEncoderC1Pin), updateEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(front_steering_test::kEncoderC2Pin), updateEncoder, CHANGE);
  Serial.begin(front_steering_test::kSerialBaudRate);
  Serial.println(F("READY,FRONT_STEERING,OUTPUT_DISABLED"));
  printHelp();
}

void loop()
{
  receiveSerial();
  steeringController.update(millis(), readEncoderCount());
}
