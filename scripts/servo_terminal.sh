#!/usr/bin/env bash
# Terminal tạm để chỉnh hai servo lái; không cung cấp lệnh chạy motor BLDC.

set -euo pipefail

servoPort="${ARDUINO_PORT:-/dev/ttyACM0}"
servoBaudRate=115200
serialFdOpen=false
frontTenths=0
rearTenths=0

decimalToTenths()
{
  local value="$1"
  if [[ ! "${value}" =~ ^([+-]?)([0-9]+)(\.([0-9]))?$ ]]; then
    return 1
  fi
  local sign="${BASH_REMATCH[1]}"
  local whole=$((10#${BASH_REMATCH[2]}))
  local fraction="${BASH_REMATCH[4]:-0}"
  convertedTenths=$((whole * 10 + 10#${fraction}))
  if [[ "${sign}" == "-" ]]; then
    convertedTenths=$((-convertedTenths))
  fi
  ((convertedTenths >= -450 && convertedTenths <= 450))
}

sendCommand()
{
  printf '%s\n' "$1" >&3
  if IFS= read -r -t 1 response <&3; then
    echo "Arduino: ${response%$'\r'}"
  else
    echo "Không nhận được phản hồi từ Arduino trong 1 giây." >&2
  fi
}

cleanup()
{
  if [[ "${serialFdOpen}" == true ]]; then
    printf 'STOP\nCENTER\n' >&3 || true
    exec 3>&- 3<&-
  fi
}

trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

if [[ ! -c "${servoPort}" ]]; then
  echo "Không tìm thấy cổng Arduino: ${servoPort}" >&2
  exit 1
fi
if [[ ! -r "${servoPort}" || ! -w "${servoPort}" ]]; then
  echo "Không có quyền đọc/ghi ${servoPort}; tài khoản cần thuộc nhóm dialout." >&2
  exit 1
fi

stty -F "${servoPort}" "${servoBaudRate}" raw -echo -hupcl
exec 3<>"${servoPort}"
serialFdOpen=true
sleep 2
while IFS= read -r -t 0.1 response <&3; do
  echo "Arduino: ${response%$'\r'}"
done

echo "Lệnh: f <độ>, r <độ>, b <trước> <sau>, center, status, q"
echo "Góc là độ lệch -45.0..45.0; ví dụ: f 5.5 hoặc b 10.0 -8.0"

while true; do
  if ! read -r -p "steering> " command argument1 argument2; then
    echo
    break
  fi
  case "${command}" in
    f)
      if ! decimalToTenths "${argument1:-}"; then
        echo "Góc cầu trước không hợp lệ." >&2
        continue
      fi
      frontTenths="${convertedTenths}"
      sendCommand "STEER,${frontTenths},${rearTenths}"
      ;;
    r)
      if ! decimalToTenths "${argument1:-}"; then
        echo "Góc cầu sau không hợp lệ." >&2
        continue
      fi
      rearTenths="${convertedTenths}"
      sendCommand "STEER,${frontTenths},${rearTenths}"
      ;;
    b)
      if ! decimalToTenths "${argument1:-}"; then
        echo "Góc cầu trước không hợp lệ." >&2
        continue
      fi
      frontValue="${convertedTenths}"
      if ! decimalToTenths "${argument2:-}"; then
        echo "Góc cầu sau không hợp lệ." >&2
        continue
      fi
      frontTenths="${frontValue}"
      rearTenths="${convertedTenths}"
      sendCommand "STEER,${frontTenths},${rearTenths}"
      ;;
    center)
      frontTenths=0
      rearTenths=0
      sendCommand "CENTER"
      ;;
    status) sendCommand "STATUS" ;;
    q|quit) break ;;
    *) echo "Lệnh hợp lệ: f, r, b, center, status, q" >&2 ;;
  esac
done
