#include "src/four_motor_controller.hpp"
#include "src/four_motor_output.hpp"
#include "src/four_motor_test_config.hpp"
#include "src/serial_commands.hpp"

namespace {

using namespace four_motor_test;

FourMotorOutput motorOutput;
const ControllerConfig controllerConfig = {
  kMaxDutyPermille,
  kWatchdogTimeoutMs,
  kMinRampDurationMs,
  kMaxRampDurationMs,
  kHardwareConfigurationConfirmed,
};
FourMotorController motorController(motorOutput, controllerConfig);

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

void printPermilleAsPercent(const uint16_t dutyPermille)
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
  printPermilleAsPercent(status.requestedDutyPermille);
  Serial.print(F(",current_percent="));
  printPermilleAsPercent(status.currentDutyPermille);
  Serial.print(F(",watchdog="));
  Serial.print(status.watchdogArmed ? F("ARMED") : F("DISARMED"));
  Serial.print(F(",watchdog_remaining_ms="));
  Serial.print(status.watchdogRemainingMs);
  Serial.print(F(",hardware_confirmed="));
  Serial.print(kHardwareConfigurationConfirmed ? F("YES") : F("NO"));
  for (uint8_t index = 0U; index < kMotorCount; ++index) {
    Serial.print(',');
    Serial.print(kMotorConfigs[index].name);
    Serial.print('=');
    if (!kMotorConfigs[index].enabled) {
      Serial.print(F("DISABLED_LOW"));
    } else {
      Serial.print(status.currentDutyPermille == 0U ? F("PWM_ZERO") : F("PWM_ACTIVE"));
    }
    Serial.print('@');
    printPermilleAsPercent(kMotorConfigs[index].enabled ? status.currentDutyPermille : 0U);
    Serial.print(F("%;BRAKE="));
    Serial.print(kMotorConfigs[index].brake.configured ? F("CONFIGURED") : F("HIGH_Z"));
    Serial.print(F(";STOP="));
    Serial.print(kMotorConfigs[index].stop.configured ? F("CONFIGURED") : F("HIGH_Z"));
  }
  Serial.println();
}

void printHelp()
{
  Serial.println(F("HELP,RUN <0.0..80.0>|RAMP <0.0..80.0> <100..10000_ms>|STOP|STATUS|HELP"));
}

void printCommandResult(const CommandResult result)
{
  switch (result) {
    case CommandResult::Ok:
      Serial.println(F("OK"));
      return;
    case CommandResult::HardwareNotConfirmed:
      Serial.println(F("ERR,HARDWARE_CONFIG_NOT_CONFIRMED"));
      return;
    case CommandResult::DutyOutOfRange:
      Serial.println(F("ERR,DUTY_OUT_OF_RANGE,0.0,80.0"));
      return;
    case CommandResult::RampDurationOutOfRange:
      Serial.println(F("ERR,RAMP_DURATION_OUT_OF_RANGE,100,10000"));
      return;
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
      printCommandResult(motorController.run(command.dutyPermille, nowMs));
      break;
    case SerialCommandType::Ramp:
      printCommandResult(motorController.ramp(command.dutyPermille, command.durationMs, nowMs));
      break;
    case SerialCommandType::Stop:
      motorController.stop(nowMs);
      Serial.println(F("OK,STOP"));
      break;
    case SerialCommandType::Status:
      motorController.keepAlive(nowMs);
      printStatus(nowMs);
      break;
    case SerialCommandType::Help:
      motorController.keepAlive(nowMs);
      printHelp();
      break;
    case SerialCommandType::Invalid:
      break;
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
      if (discardingLongLine) {
        discardingLongLine = false;
        lineLength = 0U;
        continue;
      }
      lineBuffer[lineLength] = '\0';
      if (lineLength > 0U) {
        handleCommand(lineBuffer);
      }
      lineLength = 0U;
      continue;
    }
    if (discardingLongLine) {
      continue;
    }
    if (lineLength + 1U >= kLineCapacity) {
      lineLength = 0U;
      discardingLongLine = true;
      Serial.println(F("ERR,LINE_TOO_LONG"));
      continue;
    }
    lineBuffer[lineLength++] = received;
  }
}

}  // namespace

void setup()
{
  motorController.begin(millis());
  const CommandResult autoRunResult = motorController.run(kAutoRunDutyPermille, millis());
  Serial.begin(four_motor_test::kSerialBaudRate);
  if (kAutoRunOnBoot && autoRunResult == CommandResult::Ok) {
    Serial.println(F("READY,D9_AUTO_RUN,52.0_PERCENT"));
  } else {
    motorController.stop(millis());
    Serial.println(F("ERR,AUTO_RUN_FAILED,PWM_ZERO"));
  }
  printHelp();
}

void loop()
{
  // Chế độ chẩn đoán yêu cầu D6 tiếp tục chạy dù không có terminal kết nối.
  if (kAutoRunOnBoot) {
    motorController.keepAlive(millis());
  }
  receiveSerial();
  motorController.update(millis());
}
