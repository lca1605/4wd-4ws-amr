#include "src/serial_commands.hpp"
#include "src/speed_feedback.hpp"
#include "src/three_motor_controller.hpp"
#include "src/three_motor_output.hpp"
#include "src/three_motor_test_config.hpp"

namespace {

using namespace three_motor_test;

ThreeMotorOutput motorOutput;
const ControllerConfig controllerConfig = {
  kMaxDutyPermille, kWatchdogTimeoutMs, kMinRampDurationMs, kMaxRampDurationMs};
ThreeMotorController motorController(motorOutput, controllerConfig);
char lineBuffer[kLineCapacity];
uint8_t lineLength = 0U;
bool discardingLongLine = false;

const __FlashStringHelper *modeText(const ControllerMode mode)
{
  switch (mode) {
    case ControllerMode::Stopped: return F("STOPPED");
    case ControllerMode::Running: return F("RUNNING");
    case ControllerMode::Ramping: return F("RAMPING");
    case ControllerMode::WatchdogStopped: return F("WATCHDOG_STOPPED");
  }
  return F("UNKNOWN");
}

void printPercent(const uint16_t dutyPermille)
{
  Serial.print(dutyPermille / 10U);
  Serial.print('.');
  Serial.print(dutyPermille % 10U);
}

void printStatus(const uint32_t nowMs)
{
  const ControllerStatus status = motorController.status(nowMs);
  Serial.print(F("STATUS,mode="));
  Serial.print(modeText(status.mode));
  Serial.print(F(",requested_percent="));
  printPercent(status.requestedDutyPermille);
  Serial.print(F(",current_percent="));
  printPercent(status.currentDutyPermille);
  Serial.print(F(",watchdog="));
  Serial.print(status.watchdogArmed ? F("ARMED") : F("DISARMED"));
  Serial.print(F(",watchdog_remaining_ms="));
  Serial.print(status.watchdogRemainingMs);
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    const SpeedFeedbackStatus speed = getSpeedFeedback(index);
    Serial.print(',');
    Serial.print(kMotorConfigs[index].name);
    Serial.print(F("=P:D"));
    Serial.print(kMotorConfigs[index].pwmPin);
    Serial.print(F(";S:A"));
    Serial.print(kMotorConfigs[index].speedPulsePin - 54U);
    Serial.print(F(";pulses="));
    Serial.print(speed.totalPulses);
    Serial.print(F(";hz="));
    Serial.print(speed.frequencyMilliHz / 1000UL);
    Serial.print('.');
    Serial.print((speed.frequencyMilliHz % 1000UL) / 100UL);
    Serial.print(F(";level="));
    Serial.print(speed.levelHigh ? F("HIGH") : F("LOW"));
    Serial.print(F(";duty_percent="));
    const bool motorActive = status.activeMotorIndex == kAllMotors || status.activeMotorIndex == index;
    printPercent(motorActive ? status.currentDutyPermille : 0U);
  }
  Serial.println();
}

void printHelp()
{
  Serial.println(F("HELP,RUN <0.0..50.0>|RUN D5|D2|D3 <0.0..50.0>|RAMP <0.0..50.0> <100..60000_ms>|STOP|STATUS|KEEPALIVE|HELP"));
}

int8_t motorIndexForPwmPin(const uint8_t pwmPin)
{
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    if (kMotorConfigs[index].pwmPin == pwmPin) return static_cast<int8_t>(index);
  }
  return -1;
}

void printResult(const CommandResult result)
{
  switch (result) {
    case CommandResult::Ok: Serial.println(F("OK")); return;
    case CommandResult::MotorNotFound:
      Serial.println(F("ERR,MOTOR_PIN_NOT_FOUND,VALID_D5_D2_D3")); return;
    case CommandResult::DutyOutOfRange:
      Serial.println(F("ERR,DUTY_OUT_OF_RANGE,0.0,50.0")); return;
    case CommandResult::RampDurationOutOfRange:
      Serial.println(F("ERR,RAMP_DURATION_OUT_OF_RANGE,100,60000")); return;
  }
}

void handleCommand(char *line)
{
  const uint32_t nowMs = millis();
  const SerialCommand command = parseSerialCommand(line);
  if (command.type == SerialCommandType::Invalid) {
    Serial.print(F("ERR,"));
    Serial.println(parseErrorText(command.error));
    return;
  }
  switch (command.type) {
    case SerialCommandType::Run:
      if (command.motorPwmPin == kAllMotorPins) {
        printResult(motorController.run(command.dutyPermille, nowMs));
      } else {
        const int8_t motorIndex = motorIndexForPwmPin(command.motorPwmPin);
        printResult(motorIndex < 0
          ? CommandResult::MotorNotFound
          : motorController.runMotor(
              static_cast<uint8_t>(motorIndex), command.dutyPermille, nowMs));
      }
      break;
    case SerialCommandType::Ramp:
      printResult(motorController.ramp(command.dutyPermille, command.durationMs, nowMs)); break;
    case SerialCommandType::Stop:
      motorController.stop(nowMs); Serial.println(F("OK,STOP")); break;
    case SerialCommandType::Status:
      motorController.keepAlive(nowMs); printStatus(nowMs); break;
    case SerialCommandType::KeepAlive:
      motorController.keepAlive(nowMs); Serial.println(F("OK,KEEPALIVE")); break;
    case SerialCommandType::Help: printHelp(); break;
    case SerialCommandType::Invalid: break;
  }
}

void receiveSerial()
{
  while (Serial.available() > 0) {
    const char received = static_cast<char>(Serial.read());
    if (received == '\r') continue;
    if (received == '\n') {
      if (!discardingLongLine && lineLength > 0U) {
        lineBuffer[lineLength] = '\0';
        handleCommand(lineBuffer);
      }
      discardingLongLine = false;
      lineLength = 0U;
      continue;
    }
    if (discardingLongLine) continue;
    if (lineLength + 1U >= kLineCapacity) {
      lineLength = 0U;
      discardingLongLine = true;
      motorController.stop(millis());
      Serial.println(F("ERR,LINE_TOO_LONG,STOPPED"));
      continue;
    }
    lineBuffer[lineLength++] = received;
  }
}

}  // namespace

void setup()
{
  motorController.begin(millis());
  beginSpeedFeedback(millis());
  Serial.begin(three_motor_test::kSerialBaudRate);
  Serial.println(F("READY,THREE_BLDC,PWM_ZERO"));
  printHelp();
}

void loop()
{
  receiveSerial();
  motorController.update(millis());
  updateSpeedFeedback(millis());
}
