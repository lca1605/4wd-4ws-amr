#include "src/driver_test_logic.hpp"

namespace {

constexpr uint8_t kPwmPin = 9;
constexpr uint8_t kTimerTop = 249;
constexpr uint16_t kMaxDutyPermille = 500;
constexpr uint16_t kAutoRunDutyPermille = 500;
constexpr unsigned long kMinRunDurationMs = 100;
constexpr unsigned long kMaxRunDurationMs = 10000;
constexpr unsigned long kRampIntervalMs = 20;
constexpr uint16_t kRampStepPermille = 2;
constexpr size_t kLineCapacity = 48;

char lineBuffer[kLineCapacity];
size_t lineLength = 0;
uint16_t currentDutyPermille = 0;
uint16_t targetDutyPermille = 0;
unsigned long stopAtMs = 0;
unsigned long lastRampMs = 0;
bool runActive = false;
bool stopOnDeadline = false;

void writeDuty(uint16_t dutyPermille)
{
  if (dutyPermille == 0) {
    // Ngắt output compare để D9 giữ LOW thật sự, tránh xung hẹp khi OCR2B=0.
    TCCR2A &= static_cast<uint8_t>(~_BV(COM2B1));
    digitalWrite(kPwmPin, LOW);
    OCR2B = 0;
    return;
  }
  OCR2B = driver_test_logic::dutyPermilleToCompare(dutyPermille, kTimerTop);
  TCCR2A |= _BV(COM2B1);
}

void stopDriver()
{
  runActive = false;
  stopOnDeadline = false;
  targetDutyPermille = 0;
  currentDutyPermille = 0;
  writeDuty(0);
}

void configurePwm1Khz()
{
  pinMode(kPwmPin, OUTPUT);
  digitalWrite(kPwmPin, LOW);
  // Timer2 Fast PWM, TOP=OCR2A và chia 64: 16 MHz / (64 * 250) = 1 kHz.
  TCCR2A = _BV(WGM21) | _BV(WGM20);
  TCCR2B = _BV(WGM22) | _BV(CS22);
  OCR2A = kTimerTop;
  OCR2B = 0;
}

bool parseUnsigned(const char *text, unsigned long &value)
{
  if (text == nullptr || *text == '\0') {
    return false;
  }
  value = 0;
  while (*text != '\0') {
    if (*text < '0' || *text > '9') {
      return false;
    }
    value = value * 10UL + static_cast<unsigned long>(*text - '0');
    ++text;
  }
  return true;
}

void reportStatus()
{
  Serial.print(F("STATUS,D9,"));
  Serial.print(currentDutyPermille);
  Serial.print(',');
  Serial.println(runActive ? F("RUNNING") : F("STOPPED"));
}

void handleRun(char *arguments)
{
  // Mỗi lệnh RUN mới đều hạ output trước; lệnh lỗi không được giữ lần chạy cũ.
  stopDriver();
  char *separator = strchr(arguments, ',');
  if (separator == nullptr) {
    Serial.println(F("ERR,RUN_FORMAT"));
    return;
  }
  *separator = '\0';
  unsigned long requestedDuty = 0;
  unsigned long requestedDuration = 0;
  if (!parseUnsigned(arguments, requestedDuty) ||
      !parseUnsigned(separator + 1, requestedDuration)) {
    Serial.println(F("ERR,RUN_FORMAT"));
    return;
  }
  if (requestedDuty == 0 || requestedDuty > kMaxDutyPermille) {
    Serial.println(F("ERR,DUTY_RANGE,1,500"));
    return;
  }
  if (requestedDuration < kMinRunDurationMs || requestedDuration > kMaxRunDurationMs) {
    Serial.println(F("ERR,DURATION_RANGE,100,10000"));
    return;
  }

  const unsigned long nowMs = millis();
  targetDutyPermille = static_cast<uint16_t>(requestedDuty);
  stopAtMs = nowMs + requestedDuration;
  lastRampMs = nowMs;
  runActive = true;
  stopOnDeadline = true;
  Serial.println(F("OK,RUN"));
}

void handleLine(char *line)
{
  if (strcmp(line, "STOP") == 0) {
    stopDriver();
    Serial.println(F("OK,STOP"));
    return;
  }
  if (strcmp(line, "STATUS") == 0) {
    reportStatus();
    return;
  }
  if (strncmp(line, "RUN,", 4) == 0) {
    handleRun(line + 4);
    return;
  }
  stopDriver();
  Serial.println(F("ERR,UNKNOWN_COMMAND,OUTPUT_STOPPED"));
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
      if (lineLength > 0) {
        handleLine(lineBuffer);
      }
      lineLength = 0;
      continue;
    }
    if (lineLength + 1 >= kLineCapacity) {
      lineLength = 0;
      stopDriver();
      Serial.println(F("ERR,LINE_TOO_LONG,OUTPUT_STOPPED"));
      continue;
    }
    lineBuffer[lineLength++] = received;
  }
}

void updateDriver()
{
  const unsigned long nowMs = millis();
  if (runActive && stopOnDeadline && static_cast<long>(nowMs - stopAtMs) >= 0) {
    stopDriver();
    Serial.println(F("OK,AUTO_STOP"));
    return;
  }
  if (runActive && nowMs - lastRampMs >= kRampIntervalMs) {
    lastRampMs = nowMs;
    currentDutyPermille = driver_test_logic::rampToward(
      currentDutyPermille, targetDutyPermille, kRampStepPermille);
    writeDuty(currentDutyPermille);
  }
}

}  // namespace

void setup()
{
  configurePwm1Khz();
  Serial.begin(115200);
  // Reset/cấp nguồn bắt đầu ramp ngay; STOP vẫn có thể dừng cho đến lần reset sau.
  targetDutyPermille = kAutoRunDutyPermille;
  lastRampMs = millis();
  runActive = true;
  stopOnDeadline = false;
  Serial.println(F("READY,AUTO_RUN,D9,1000HZ,TARGET_DUTY,500"));
}

void loop()
{
  receiveSerial();
  updateDriver();
}
