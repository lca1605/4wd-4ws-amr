#!/usr/bin/env bash
# Terminal test servo cầu trước; luôn STOP khi thoát.

set -euo pipefail

repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "${repoRoot}/scripts/lib/arduino_test_upload.sh"

serialFdOpen=false
serialBaudRate=115200

cleanup()
{
  if [[ "${serialFdOpen}" == true ]]; then
    printf 'STOP\n' >&3 || true
    exec 3>&- 3<&-
  fi
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

detectPort()
{
  if [[ -n "${ARDUINO_PORT:-}" ]]; then
    printf '%s\n' "${ARDUINO_PORT}"
    return
  fi
  local candidates=()
  local candidate
  while IFS= read -r candidate; do candidates+=("${candidate}"); done \
    < <(compgen -G '/dev/serial/by-id/*Arduino*' || true)
  if ((${#candidates[@]} == 0)); then
    while IFS= read -r candidate; do candidates+=("${candidate}"); done \
      < <(compgen -G '/dev/ttyACM*' || true)
  fi
  if ((${#candidates[@]} != 1)); then
    echo "Không xác định được duy nhất một cổng Mega; đặt ARDUINO_PORT=/dev/ttyACM..." >&2
    return 1
  fi
  printf '%s\n' "${candidates[0]}"
}

serialPort="$(detectPort)"
if [[ ! -c "${serialPort}" || ! -r "${serialPort}" || ! -w "${serialPort}" ]]; then
  echo "Cổng không tồn tại hoặc không đủ quyền: ${serialPort}" >&2
  exit 1
fi

echo "Sắp compile/upload firmware test servo cầu trước vào ${serialPort}."
echo "Upload sẽ reset Mega; firmware boot với PWM và EN đều LOW."
echo "Chỉ tiếp tục khi cầu trước kê tự do và có thể ngắt nguồn 12 V ngay."
uploadTestFirmware \
  "${repoRoot}" "arduino_mega_front_steering_test" "front_steering_test_upload" "${serialPort}"

stty -F "${serialPort}" "${serialBaudRate}" raw -echo -hupcl
exec 3<>"${serialPort}"
serialFdOpen=true
sleep 2
printf 'STOP\n' >&3

echo "Lệnh: MOVE R|L <ms> <0.1..100.0>, STEP R|L <steps> <0.1..100.0>, STOP, STATUS, ZERO, HELP, q"
while true; do
  while IFS= read -r -t 0.05 response <&3; do
    echo "Mega: ${response%$'\r'}"
  done
  if ! IFS= read -r -p "front-steering> " command; then
    echo
    break
  fi
  if [[ "${command}" == "q" || "${command}" == "quit" ]]; then
    break
  fi
  [[ -z "${command}" ]] && continue
  printf '%s\n' "${command^^}" >&3
done
