#include <Arduino.h>
#include <string.h>

#include "src/yellow_driver_test_logic.hpp"

namespace {
constexpr uint8_t kPwmPin = 9U;
constexpr uint32_t kBaudRate = 115200UL;
constexpr uint32_t kWatchdogMs = 10000UL;
constexpr size_t kLineCapacity = 48U;
char lineBuffer[kLineCapacity];
size_t lineLength = 0U;
uint16_t dutyPermille = 0U;
uint32_t lastCommandMs = 0UL;
bool watchdogArmed = false;

void writeDuty(const uint16_t duty)
{
  if (duty == 0U) {
    TCCR2A &= static_cast<uint8_t>(~_BV(COM2B1));
    digitalWrite(kPwmPin, LOW);
    OCR2B = 0U;
    return;
  }
  OCR2B = yellow_driver_test::dutyToCompare(duty);
  TCCR2A |= _BV(COM2B1);
}

void stopDriver()
{
  dutyPermille = 0U;
  watchdogArmed = false;
  writeDuty(0U);
}

void printPercent(const uint16_t duty)
{
  Serial.print(duty / 10U);
  Serial.print('.');
  Serial.print(duty % 10U);
}

void printStatus()
{
  Serial.print(F("STATUS,PWM_D9,duty_percent="));
  printPercent(dutyPermille);
  Serial.print(F("watchdog="));
  Serial.println(watchdogArmed ? F("ARMED") : F("DISARMED"));
}

char *trimLine(char *line)
{
  while (*line == ' ' || *line == '\t') ++line;
  size_t length = strlen(line);
  while (length > 0U && (line[length - 1U] == ' ' || line[length - 1U] == '\t')) {
    line[--length] = '\0';
  }
  return line;
}

void handleLine(char *line)
{
  line = trimLine(line);
  if (strcmp(line, "STOP") == 0) {
    stopDriver();
    Serial.println(F("OK,STOP"));
    return;
  }
  if (strcmp(line, "STATUS") == 0) {
    if (watchdogArmed) lastCommandMs = millis();
    printStatus();
    return;
  }
  if (strcmp(line, "KEEPALIVE") == 0) {
    if (watchdogArmed) lastCommandMs = millis();
    Serial.println(F("OK,KEEPALIVE"));
    return;
  }
  if (strcmp(line, "HELP") == 0) {
    Serial.println(F("HELP,RUN <0.0..50.0>|STOP|STATUS|KEEPALIVE|HELP"));
    return;
  }
  if (strncmp(line, "RUN ", 4) == 0 || strncmp(line, "RUN\t", 4) == 0) {
    uint16_t requested = 0U;
    if (!yellow_driver_test::parsePercent(line + 4, requested)) {
      stopDriver();
      Serial.println(F("ERR,DUTY_OUT_OF_RANGE,0.0,50.0"));
      return;
    }
    dutyPermille = requested;
    writeDuty(dutyPermille);
    lastCommandMs = millis();
    watchdogArmed = dutyPermille > 0U;
    Serial.println(F("OK,RUN"));
    return;
  }
  stopDriver();
  Serial.println(F("ERR,UNKNOWN_COMMAND,STOPPED"));
}

void receiveSerial()
{
  while (Serial.available() > 0) {
    const char received = static_cast<char>(Serial.read());
    if (received == '\r') continue;
    if (received == '\n') {
      lineBuffer[lineLength] = '\0';
      if (lineLength > 0U) handleLine(lineBuffer);
      lineLength = 0U;
      continue;
    }
    if (lineLength + 1U >= kLineCapacity) {
      lineLength = 0U;
      stopDriver();
      Serial.println(F("ERR,LINE_TOO_LONG,STOPPED"));
      continue;
    }
    lineBuffer[lineLength++] = received;
  }
}

}  // namespace

void setup()
{
  pinMode(kPwmPin, OUTPUT);
  digitalWrite(kPwmPin, LOW);
  TCCR2A = _BV(WGM21) | _BV(WGM20);
  TCCR2B = _BV(WGM22) | _BV(CS22);
  OCR2A = 249U;
  OCR2B = 0U;
  stopDriver();
  Serial.begin(kBaudRate);
  Serial.println(F("READY,YELLOW_DRIVER,D9,PWM_ZERO"));
}

void loop()
{
  receiveSerial();
  if (watchdogArmed && millis() - lastCommandMs >= kWatchdogMs) {
    stopDriver();
    Serial.println(F("OK,WATCHDOG_STOP"));
  }
}
