cmake_minimum_required(VERSION 3.20)
project(arm_car_front_steering_test LANGUAGES CXX)

find_program(ARDUINO_CLI_EXECUTABLE arduino-cli
  HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/bin"
  REQUIRED
)

set(ARDUINO_FQBN "arduino:avr:mega" CACHE STRING "FQBN Arduino Mega")
set(ARDUINO_PORT "/dev/ttyACM0" CACHE STRING "Cổng nạp Arduino")
set(ARDUINO_BUILD_DIR "${CMAKE_BINARY_DIR}/arduino-build")
set(ARDUINO_CLI_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli-config.yaml"
  CACHE FILEPATH "Cấu hình Arduino CLI")
set(ARDUINO_CLI_CACHE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli/cache"
  CACHE PATH "Cache Arduino CLI")

add_custom_target(front_steering_test_compile
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMENT "Biên dịch firmware test servo lái cầu trước"
  VERBATIM
)

add_custom_target(front_steering_test_upload
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" upload --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --port "${ARDUINO_PORT}"
    --input-dir "${ARDUINO_BUILD_DIR}"
  COMMENT "Biên dịch và nạp firmware test servo lái cầu trước"
  VERBATIM
)

enable_testing()
add_executable(front_steering_test_host_tests
  tests/front_steering_test_host_tests.cpp
  src/front_steering_controller.cpp
  src/serial_commands.cpp
)
target_compile_features(front_steering_test_host_tests PRIVATE cxx_std_17)
target_compile_options(front_steering_test_host_tests PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(front_steering_test_host_tests PRIVATE src)
add_test(NAME front_steering_test_host_tests COMMAND front_steering_test_host_tests)
