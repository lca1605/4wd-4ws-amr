#!/usr/bin/env bash
# Terminal chẩn đoán D9: nhập trực tiếp phần trăm, luôn gửi STOP khi thoát.

set -euo pipefail

repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "${repoRoot}/scripts/lib/arduino_test_upload.sh"

serialBaudRate=115200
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
    echo "Không xác định được duy nhất một cổng Arduino." >&2
    if ((${#candidates[@]} > 0)); then
      printf 'Ứng viên: %s\n' "${candidates[@]}" >&2
    fi
    echo "Hãy đặt ARDUINO_PORT=/dev/ttyACM... sau khi xác nhận đúng Mega." >&2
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

echo "Mở ${serialPort} có thể reset Mega và kích hoạt ngắn duty auto-run hiện tại."
echo "Chỉ tiếp tục khi xe đã kê chắc và có phương án ngắt nguồn động lực."
uploadTestFirmware \
  "${repoRoot}" "arduino_mega_four_motor_test" "four_motor_test_upload" "${serialPort}"
stty -F "${serialPort}" "${serialBaudRate}" raw -echo -hupcl
exec 3<>"${serialPort}"
serialFdOpen=true

# Gửi nhiều lần để ít nhất một STOP đến sau khi bootloader nhường quyền cho sketch.
for _ in {1..12}; do
  printf 'STOP\n' >&3 || true
  sleep 0.2
done
while IFS= read -r -t 0.05 response <&3; do
  printf 'Arduino: %s\n' "${response%$'\r'}"
done

sendCommand()
{
  local command="$1"
  local response
  local receivedResponse=false

  printf '%s\n' "${command}" >&3
  if IFS= read -r -t 1 response <&3; then
    printf 'Arduino: %s\n' "${response%$'\r'}"
    receivedResponse=true
    while IFS= read -r -t 0.05 response <&3; do
      printf 'Arduino: %s\n' "${response%$'\r'}"
    done
  fi

  if [[ "${receivedResponse}" == false ]]; then
    printf 'Đã gửi: %s (không có phản hồi serial; output không bị tự STOP)\n' "${command}" >&2
  fi
}

sendPercent()
{
  local percent="$1"
  local wholePart="${percent%%.*}"
  local decimalPart=0
  if [[ "${percent}" == *.* ]]; then
    decimalPart="${percent#*.}"
  fi

  if ((10#${wholePart} > 80 || (10#${wholePart} == 80 && 10#${decimalPart} > 0))); then
    echo "Duty vượt giới hạn firmware 80.0%." >&2
  else
    sendCommand "RUN ${percent}"
  fi
}

echo "Nhập duty 0.0..80.0, ví dụ: 20, 52.5, 80"
echo "Lệnh khác: status, stop, help, q"
while true; do
  if ! IFS= read -r -p "D9 duty %> " input; then
    echo
    break
  fi

  case "${input,,}" in
    q|quit|exit)
      break
      ;;
    stop)
      sendCommand "STOP"
      ;;
    status)
      sendCommand "STATUS"
      ;;
    help)
      sendCommand "HELP"
      ;;
    '')
      ;;
    *)
      if [[ "${input}" =~ ^([0-9]{1,2}|100)(\.[0-9])?$ ]]; then
        sendPercent "${input}"
      else
        echo "Giá trị không hợp lệ. Hãy nhập 0.0..80.0 hoặc status/stop/help/q." >&2
      fi
      ;;
  esac
done
