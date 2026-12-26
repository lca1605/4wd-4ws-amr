#!/usr/bin/env bash
# Terminal test một driver; mọi lần chạy đều bị firmware giới hạn thời gian.

set -euo pipefail

repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "${repoRoot}/scripts/lib/arduino_test_upload.sh"

driverPort="${ARDUINO_PORT:-/dev/ttyACM0}"
driverBaudRate=115200
serialFdOpen=false

sendCommand()
{
  printf '%s\n' "$1" >&3
  if IFS= read -r -t 1 response <&3; then
    echo "Arduino: ${response%$'\r'}"
  else
    echo "Không nhận được phản hồi từ Arduino trong 1 giây." >&2
  fi
}

percentToPermille()
{
  local value="$1"
  if [[ ! "${value}" =~ ^([0-9]+)(\.([0-9]))?$ ]]; then
    return 1
  fi
  local whole=$((10#${BASH_REMATCH[1]}))
  local fraction="${BASH_REMATCH[3]:-0}"
  convertedPermille=$((whole * 10 + 10#${fraction}))
  ((convertedPermille >= 1 && convertedPermille <= 500))
}

validDuration()
{
  [[ "$1" =~ ^[0-9]+$ ]] && ((10#$1 >= 100 && 10#$1 <= 10000))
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

if [[ ! -c "${driverPort}" ]]; then
  echo "Không tìm thấy cổng Arduino: ${driverPort}" >&2
  exit 1
fi
if [[ ! -r "${driverPort}" || ! -w "${driverPort}" ]]; then
  echo "Không có quyền đọc/ghi ${driverPort}; tài khoản cần thuộc nhóm dialout." >&2
  exit 1
fi

echo "Nạp firmware test D9 có thể reset Mega và khởi động auto-ramp hiện tại."
echo "Chỉ tiếp tục khi xe đã kê chắc và có phương án ngắt nguồn động lực."
uploadTestFirmware \
  "${repoRoot}" "arduino_mega_driver_test" "driver_test_upload" "${driverPort}"
stty -F "${driverPort}" "${driverBaudRate}" raw -echo -hupcl
exec 3<>"${driverPort}"
serialFdOpen=true
sleep 2
while IFS= read -r -t 0.1 response <&3; do
  echo "Arduino: ${response%$'\r'}"
done

echo "Lệnh: run <duty_%> <thời_gian_ms>, stop, status, q"
echo "Giới hạn: duty 0.1..50.0%, thời gian 100..10000 ms. Ví dụ: run 5.0 500"

while true; do
  if ! read -r -p "driver-d9> " command argument1 argument2; then
    echo
    break
  fi
  case "${command}" in
    run)
      if ! percentToPermille "${argument1:-}"; then
        echo "Duty không hợp lệ; dùng 0.1..50.0%." >&2
        continue
      fi
      dutyPermille="${convertedPermille}"
      if ! validDuration "${argument2:-}"; then
        echo "Thời gian không hợp lệ; dùng 100..10000 ms." >&2
        continue
      fi
      sendCommand "RUN,${dutyPermille},${argument2}"
      ;;
    stop) sendCommand "STOP" ;;
    status) sendCommand "STATUS" ;;
    q|quit) break ;;
    *) echo "Lệnh hợp lệ: run, stop, status, q" >&2 ;;
  esac
done
