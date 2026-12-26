#include "src/pwm_pin_test_logic.hpp"

namespace {

constexpr uint32_t kSerialBaudRate = 115200UL;
constexpr uint16_t kTestDutyPermille = 400U;
constexpr uint32_t kOutputTimeoutMs = 10000UL;
constexpr uint8_t kNoPin = 0xFFU;
constexpr uint8_t kLineCapacity = 32U;

uint8_t selectedPin = kNoPin;
uint32_t lastCommandMs = 0UL;
char lineBuffer[kLineCapacity];
uint8_t lineLength = 0U;

void stopAllPins()
{
  for (uint8_t pin = 2U; pin <= 13U; ++pin) {
    analogWrite(pin, 0U);
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  selectedPin = kNoPin;
}

void selectPin(const uint8_t pin)
{
  stopAllPins();
  analogWrite(pin, pwm_pin_test::dutyPermilleToPwm8Bit(kTestDutyPermille));
  selectedPin = pin;
  lastCommandMs = millis();
}

void printStatus()
{
  Serial.print(F("STATUS,pin="));
  if (selectedPin == kNoPin) {
    Serial.print(F("NONE"));
  } else {
    Serial.print(selectedPin);
  }
  Serial.print(F(",duty_percent="));
  Serial.print(selectedPin == kNoPin ? 0 : 40);
  Serial.println(F(",timeout_ms=10000"));
}

void handleLine()
{
  const pwm_pin_test::Command command = pwm_pin_test::parseCommand(lineBuffer);
  switch (command.type) {
    case pwm_pin_test::CommandType::SelectPin:
      selectPin(command.pin);
      Serial.print(F("OK,PIN="));
      Serial.print(command.pin);
      Serial.println(F(",DUTY=40.0"));
      break;
    case pwm_pin_test::CommandType::Stop:
      stopAllPins();
      Serial.println(F("OK,STOP"));
      break;
    case pwm_pin_test::CommandType::Status:
      if (selectedPin != kNoPin) {
        lastCommandMs = millis();
      }
      printStatus();
      break;
    case pwm_pin_test::CommandType::Help:
      Serial.println(F("HELP,PIN <2..13>|STOP|STATUS|HELP"));
      break;
    case pwm_pin_test::CommandType::Invalid:
      stopAllPins();
      Serial.println(F("ERR,INVALID_COMMAND,OUTPUT_STOPPED"));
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
      lineBuffer[lineLength] = '\0';
      if (lineLength > 0U) {
        handleLine();
      }
      lineLength = 0U;
      continue;
    }
    if (lineLength + 1U >= kLineCapacity) {
      lineLength = 0U;
      stopAllPins();
      Serial.println(F("ERR,LINE_TOO_LONG,OUTPUT_STOPPED"));
      continue;
    }
    lineBuffer[lineLength++] = received;
  }
}

}  // namespace

void setup()
{
  stopAllPins();
  Serial.begin(kSerialBaudRate);
  Serial.println(F("READY,PWM_PIN_TEST,D2_TO_D13,BOOT_LOW"));
  Serial.println(F("HELP,PIN <2..13>|STOP|STATUS|HELP"));
}

void loop()
{
  receiveSerial();
  if (selectedPin != kNoPin && millis() - lastCommandMs >= kOutputTimeoutMs) {
    stopAllPins();
    Serial.println(F("TIMEOUT,OUTPUT_STOPPED"));
  }
}
