cmake_minimum_required(VERSION 3.20)
project(arm_car_mega_four_motor_test LANGUAGES CXX)

find_program(ARDUINO_CLI_EXECUTABLE arduino-cli
  HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/bin"
  REQUIRED
)

set(ARDUINO_FQBN "arduino:avr:mega" CACHE STRING "FQBN của board Arduino")
set(ARDUINO_PORT "/dev/ttyACM0" CACHE STRING "Cổng serial dùng để nạp firmware")
set(ARDUINO_BUILD_DIR "${CMAKE_BINARY_DIR}/arduino-build")
set(ARDUINO_SKETCH_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(ARDUINO_CLI_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli-config.yaml"
  CACHE FILEPATH "Tệp cấu hình Arduino CLI cục bộ")
set(ARDUINO_CLI_CACHE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli/cache"
  CACHE PATH "Cache Arduino CLI cục bộ")

add_custom_target(four_motor_test_compile
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}" "${ARDUINO_SKETCH_DIR}"
  COMMENT "Biên dịch firmware test đồng thời bốn motor"
  VERBATIM
)

add_custom_target(four_motor_test_upload
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}" "${ARDUINO_SKETCH_DIR}"
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" upload --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --port "${ARDUINO_PORT}" --input-dir "${ARDUINO_BUILD_DIR}"
  COMMENT "Biên dịch và nạp firmware test đồng thời bốn motor"
  VERBATIM
)

enable_testing()
add_executable(four_motor_test_host_tests
  tests/four_motor_test_host_tests.cpp
  src/four_motor_controller.cpp
  src/serial_commands.cpp
)
target_compile_features(four_motor_test_host_tests PRIVATE cxx_std_17)
target_compile_options(four_motor_test_host_tests PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(four_motor_test_host_tests PRIVATE src)
add_test(NAME four_motor_test_host_tests COMMAND four_motor_test_host_tests)
