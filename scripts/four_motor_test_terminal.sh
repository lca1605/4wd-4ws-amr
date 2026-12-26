#!/usr/bin/env bash
# Terminal firmware test bốn motor; luôn yêu cầu STOP khi thoát.

set -euo pipefail

repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "${repoRoot}/scripts/lib/arduino_test_upload.sh"

serialBaudRate=115200
serialFdOpen=false
autoRunPercent="${FOUR_MOTOR_AUTO_RUN_PERCENT:-}"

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
    echo "Không xác định được duy nhất một cổng Arduino." >&2
    if ((${#candidates[@]} > 0)); then
      printf 'Ứng viên: %s\n' "${candidates[@]}" >&2
    fi
    echo "Hãy đặt ARDUINO_PORT=/dev/ttyACM... sau khi xác nhận đúng board." >&2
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
if [[ ! -c "${serialPort}" ]]; then
  echo "Không tìm thấy cổng serial: ${serialPort}" >&2
  exit 1
fi
if [[ ! -r "${serialPort}" || ! -w "${serialPort}" ]]; then
  echo "Không có quyền đọc/ghi ${serialPort}; kiểm tra nhóm dialout." >&2
  exit 1
fi

echo "Sắp mở ${serialPort}. Việc mở cổng có thể reset Mega."
echo "Chỉ tiếp tục khi xe đã kê chắc và có phương án ngắt nguồn động lực."
uploadTestFirmware \
  "${repoRoot}" "arduino_mega_four_motor_test" "four_motor_test_upload" "${serialPort}"
stty -F "${serialPort}" "${serialBaudRate}" raw -echo -hupcl
exec 3<>"${serialPort}"
serialFdOpen=true
sleep 2
while IFS= read -r -t 0.1 response <&3; do
  echo "Arduino: ${response%$'\r'}"
done

sendCommand()
{
  printf '%s\n' "$1" >&3
  if IFS= read -r -t 1 response <&3; then
    echo "Arduino: ${response%$'\r'}"
    return 0
  fi
  echo "Không nhận phản hồi trong 1 giây; gửi STOP để về safe state." >&2
  printf 'STOP\n' >&3 || true
  return 1
}

if [[ -n "${autoRunPercent}" ]]; then
  echo "Chế độ liên tục: RUN ${autoRunPercent}; gửi STATUS mỗi 5 giây để giữ watchdog."
  sendCommand "RUN ${autoRunPercent}"
  while true; do
    sleep 5
    sendCommand "STATUS"
  done
fi

echo "Lệnh: RUN <percent>, RAMP <percent> <duration_ms>, STOP, STATUS, HELP, q"
while true; do
  if ! IFS= read -r -p "four-motor> " command; then
    echo
    break
  fi
  if [[ "${command}" == "q" || "${command}" == "quit" ]]; then
    break
  fi
  if [[ -z "${command}" ]]; then
    continue
  fi
  sendCommand "${command^^}"
done
