#!/usr/bin/env bash
# Terminal test ba ZS-X11H; luôn gửi STOP khi thoát.

set -euo pipefail

repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "${repoRoot}/scripts/lib/arduino_test_upload.sh"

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
    echo "Không xác định được duy nhất một cổng Arduino; đặt ARDUINO_PORT=/dev/ttyACM..." >&2
    return 1
  fi
  printf '%s\n' "${candidates[0]}"
}

serialFdOpen=false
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

serialPort="$(detectPort)"
if [[ ! -c "${serialPort}" || ! -r "${serialPort}" || ! -w "${serialPort}" ]]; then
  echo "Cổng không tồn tại hoặc không có quyền đọc/ghi: ${serialPort}" >&2
  exit 1
fi

echo "Sắp compile/upload test ba BLDC vào ${serialPort}; upload sẽ reset Mega."
echo "Chỉ tiếp tục khi đã đo S-G <=5V, xe kê chắc và có cách ngắt nguồn động lực."
uploadTestFirmware "${repoRoot}" "arduino_mega_three_motor_test" \
  "three_motor_test_upload" "${serialPort}"
stty -F "${serialPort}" 115200 raw -echo -hupcl
exec 3<>"${serialPort}"
serialFdOpen=true
sleep 2
while IFS= read -r -t 0.1 response <&3; do echo "Mega: ${response%$'\r'}"; done

sendCommand()
{
  printf '%s\n' "$1" >&3
  if IFS= read -r -t 1 response <&3; then
    echo "Mega: ${response%$'\r'}"
  else
    echo "Không nhận phản hồi; đã gửi STOP." >&2
    printf 'STOP\n' >&3 || true
    return 1
  fi
}

echo "Lệnh: RUN <0..50>, RUN D5|D2|D3 <0..50>, RAMP <0..50> <100..60000_ms>, STOP, STATUS, KEEPALIVE, HELP, q"
echo "Khi đang chạy, gửi STATUS hoặc KEEPALIVE trước mỗi 10 giây."
while true; do
  if ! IFS= read -r -p "three-bldc> " command; then echo; break; fi
  [[ "${command}" == "q" || "${command}" == "quit" ]] && break
  [[ -z "${command}" ]] && continue
  sendCommand "${command^^}"
done
