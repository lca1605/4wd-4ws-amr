#!/usr/bin/env bash

# Helper dùng chung: cấu hình, compile và nạp đúng firmware test trước khi mở terminal.
uploadTestFirmware()
{
  local repoRoot="$1"
  local projectName="$2"
  local uploadTarget="$3"
  local serialPort="$4"
  local projectDir="${repoRoot}/tests/${projectName}"
  local buildDir="${projectDir}/build"

  if [[ "${SKIP_FIRMWARE_UPLOAD:-0}" == "1" ]]; then
    echo "Bỏ qua upload theo SKIP_FIRMWARE_UPLOAD=1; firmware trên Mega có thể lệch protocol."
    return 0
  fi
  if [[ ! -f "${projectDir}/CMakeLists.txt" ]]; then
    echo "Không tìm thấy project firmware test: ${projectDir}" >&2
    return 1
  fi
  if [[ ! -c "${serialPort}" ]]; then
    echo "Không tìm thấy cổng Arduino: ${serialPort}" >&2
    return 1
  fi

  echo "Compile và nạp ${projectName} vào ${serialPort}..."
  cmake -S "${projectDir}" -B "${buildDir}" -DARDUINO_PORT="${serialPort}"
  cmake --build "${buildDir}" --target "${uploadTarget}"
  echo "Đã nạp ${projectName}; chuẩn bị mở terminal đúng protocol."
}
