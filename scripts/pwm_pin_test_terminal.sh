#!/usr/bin/env bash
# Chọn từng chân D2-D13 phát PWM 40%; luôn STOP khi thoát.

set -euo pipefail

repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "${repoRoot}/scripts/lib/arduino_test_upload.sh"

serialFdOpen=false

detectPort()
{
  if [[ -n "${ARDUINO_PORT:-}" ]]; then
    printf '%s\n' "${ARDUINO_PORT}"
    return
  fi
  local candidates=()
  local candidate
  while IFS= read -r candidate; do
    candidates+=("${candidate}")
  done < <(compgen -G '/dev/serial/by-id/*Arduino*' || true)
  if ((${#candidates[@]} == 0)); then
    while IFS= read -r candidate; do
      candidates+=("${candidate}")
    done < <(compgen -G '/dev/ttyACM*' || true)
  fi
  if ((${#candidates[@]} != 1)); then
    echo "Không xác định được duy nhất một cổng Mega; đặt ARDUINO_PORT thủ công." >&2
    return 1
  fi
  printf '%s\n' "${candidates[0]}"
}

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
echo "Mở ${serialPort}; firmware boot với D2-D13 LOW."
echo "Mỗi số chân sẽ làm motor nối vào chân đó có thể chạy ở 40% trong tối đa 10 giây."
uploadTestFirmware \
  "${repoRoot}" "arduino_mega_pwm_pin_test" "pwm_pin_test_upload" "${serialPort}"
stty -F "${serialPort}" 115200 raw -echo -hupcl
exec 3<>"${serialPort}"
serialFdOpen=true
sleep 2
printf 'STOP\n' >&3

sendCommand()
{
  local command="$1"
  local response
  printf '%s\n' "${command}" >&3
  if IFS= read -r -t 1 response <&3; then
    printf 'Arduino: %s\n' "${response%$'\r'}"
  else
    printf 'Đã gửi: %s (không nhận phản hồi serial)\n' "${command}" >&2
  fi
}

echo "Nhập chân 2..13; lệnh: stop, status, help, q"
while true; do
  if ! IFS= read -r -p "PWM pin> " input; then
    echo
    break
  fi
  case "${input,,}" in
    q|quit|exit) break ;;
    stop) sendCommand "STOP" ;;
    status) sendCommand "STATUS" ;;
    help) sendCommand "HELP" ;;
    2|3|4|5|6|7|8|9|10|11|12|13) sendCommand "PIN ${input}" ;;
    '') ;;
    *) echo "Chỉ hỗ trợ D2-D13 hoặc stop/status/help/q." >&2 ;;
  esac
done
