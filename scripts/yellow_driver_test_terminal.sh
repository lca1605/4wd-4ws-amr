#!/usr/bin/env bash
set -euo pipefail
repoRoot="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
source "${repoRoot}/scripts/lib/arduino_test_upload.sh"
serialFdOpen=false
detectPort() {
  if [[ -n "${ARDUINO_PORT:-}" ]]; then printf '%s\n' "${ARDUINO_PORT}"; return; fi
  local candidates=() candidate
  while IFS= read -r candidate; do candidates+=("${candidate}"); done < <(compgen -G '/dev/serial/by-id/*Arduino*' || true)
  if ((${#candidates[@]} == 0)); then
    while IFS= read -r candidate; do candidates+=("${candidate}"); done < <(compgen -G '/dev/ttyACM*' || true)
  fi
  if ((${#candidates[@]} != 1)); then echo "Hãy đặt ARDUINO_PORT=/dev/ttyACM..." >&2; return 1; fi
  printf '%s\n' "${candidates[0]}"
}
cleanup() { if [[ "${serialFdOpen}" == true ]]; then printf 'STOP\n' >&3 || true; exec 3>&- 3<&-; fi; }
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
serialPort="$(detectPort)"
if [[ ! -c "${serialPort}" || ! -r "${serialPort}" || ! -w "${serialPort}" ]]; then echo "Cổng serial không hợp lệ: ${serialPort}" >&2; exit 1; fi
echo "Sắp upload test driver vàng vào ${serialPort}; upload sẽ reset Mega."
echo "Đảm bảo xe kê chắc, nguồn động lực có thể ngắt và P có pull-down 10 kΩ."
uploadTestFirmware "${repoRoot}" "arduino_mega_yellow_driver_test" "yellow_driver_test_upload" "${serialPort}"
stty -F "${serialPort}" 115200 raw -echo -hupcl
exec 3<>"${serialPort}"
serialFdOpen=true
sleep 2
while IFS= read -r -t 0.1 response <&3; do echo "Mega: ${response%$'\r'}"; done
drainResponses() {
  while IFS= read -r -t 0.05 response <&3; do
    echo "Mega: ${response%$'\r'}"
  done
}
sendCommand() {
  # Watchdog có thể phát OK,WATCHDOG_STOP khi người dùng đang ở prompt;
  # xả dòng tồn đọng trước/sau lệnh để không gán nhầm cho RUN kế tiếp.
  drainResponses
  printf '%s\n' "$1" >&3
  if IFS= read -r -t 1 response <&3; then
    echo "Mega: ${response%$'\r'}"
    drainResponses
  else
    echo "Không nhận phản hồi; đã gửi STOP." >&2
    printf 'STOP\n' >&3 || true
  fi
}
echo "Lệnh: RUN <0..50>, STOP, STATUS, KEEPALIVE, HELP, q"
while true; do
  if ! IFS= read -r -p "yellow-d9> " command; then echo; break; fi
  [[ "${command}" == "q" || "${command}" == "quit" ]] && break
  [[ -z "${command}" ]] && continue
  # Loại khoảng trắng đầu/cuối để lệnh không bị firmware hiểu là UNKNOWN_COMMAND.
  command="${command#"${command%%[![:space:]]*}"}"
  command="${command%"${command##*[![:space:]]}"}"
  sendCommand "${command^^}"
done
