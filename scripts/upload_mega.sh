#!/usr/bin/env bash
# Biên dịch và nạp sketch hiện tại vào Arduino Mega bằng target CMake.

set -euo pipefail

repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
firmwareDir="${repoRoot}/arduino_mega_firmware"
buildDir="${firmwareDir}/build"
arduinoCli="${repoRoot}/.tools/bin/arduino-cli"
arduinoPort="${ARDUINO_PORT:-/dev/ttyACM0}"
arduinoFqbn="${ARDUINO_FQBN:-arduino:avr:mega}"

if [[ ! -x "${arduinoCli}" ]]; then
  echo "Không tìm thấy arduino-cli. Hãy cài Arduino CLI và core arduino:avr trước." >&2
  exit 1
fi

if [[ ! -e "${arduinoPort}" ]]; then
  echo "Không tìm thấy cổng Arduino: ${arduinoPort}" >&2
  exit 1
fi

cmake -S "${firmwareDir}" -B "${buildDir}" \
  -DARDUINO_CLI_EXECUTABLE="${arduinoCli}" \
  -DARDUINO_PORT="${arduinoPort}" \
  -DARDUINO_FQBN="${arduinoFqbn}"
cmake --build "${buildDir}" --target mega_upload
