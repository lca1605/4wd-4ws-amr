cmake_minimum_required(VERSION 3.20)

# Arduino CLI đảm nhiệm toolchain AVR; CMake chỉ điều phối build/nạp nhất quán.
project(arm_car_mega_firmware LANGUAGES NONE)

find_program(ARDUINO_CLI_EXECUTABLE arduino-cli
  HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../.tools/bin"
  REQUIRED
)

set(ARDUINO_FQBN "arduino:avr:mega" CACHE STRING "FQBN của board Arduino")
set(ARDUINO_PORT "/dev/ttyACM0" CACHE STRING "Cổng serial dùng để nạp firmware")
set(ARDUINO_BUILD_DIR "${CMAKE_BINARY_DIR}/arduino-build")
set(ARDUINO_SKETCH_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(
  ARDUINO_CLI_CONFIG_FILE
  "${CMAKE_CURRENT_SOURCE_DIR}/../.tools/arduino-cli-config.yaml"
  CACHE FILEPATH
  "Tệp cấu hình Arduino CLI lưu toolchain cục bộ trong project"
)
set(
  ARDUINO_CLI_CACHE_DIR
  "${CMAKE_CURRENT_SOURCE_DIR}/../.tools/arduino-cli/cache"
  CACHE PATH
  "Cache Arduino CLI lưu cục bộ trong project"
)

add_custom_target(mega_compile
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile
    --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}"
    --output-dir "${ARDUINO_BUILD_DIR}"
    "${ARDUINO_SKETCH_DIR}"
  COMMENT "Biên dịch firmware cho Arduino Mega"
  VERBATIM
)

add_custom_target(mega_upload
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile
    --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}"
    --output-dir "${ARDUINO_BUILD_DIR}"
    "${ARDUINO_SKETCH_DIR}"
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" upload
    --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}"
    --port "${ARDUINO_PORT}"
    --input-dir "${ARDUINO_BUILD_DIR}"
  COMMENT "Biên dịch và nạp firmware vào Arduino Mega"
  VERBATIM
)
