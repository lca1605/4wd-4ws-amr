cmake_minimum_required(VERSION 3.20)
project(arm_car_mega_pwm_pin_test LANGUAGES CXX)

find_program(ARDUINO_CLI_EXECUTABLE arduino-cli
  HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/bin"
  REQUIRED
)

set(ARDUINO_FQBN "arduino:avr:mega" CACHE STRING "FQBN của board Arduino")
set(ARDUINO_PORT "/dev/ttyACM0" CACHE STRING "Cổng serial dùng để nạp firmware")
set(ARDUINO_BUILD_DIR "${CMAKE_BINARY_DIR}/arduino-build")
set(ARDUINO_CLI_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli-config.yaml")
set(ARDUINO_CLI_CACHE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli/cache")

add_custom_target(pwm_pin_test_compile
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMENT "Biên dịch firmware test lần lượt chân PWM D2-D13"
  VERBATIM
)

add_custom_target(pwm_pin_test_upload
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}"
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" upload --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --port "${ARDUINO_PORT}" --input-dir "${ARDUINO_BUILD_DIR}"
  COMMENT "Nạp firmware test lần lượt chân PWM D2-D13"
  VERBATIM
)

enable_testing()
add_executable(pwm_pin_test_host_tests
  tests/pwm_pin_test_host_tests.cpp
  src/pwm_pin_test_logic.cpp
)
target_compile_features(pwm_pin_test_host_tests PRIVATE cxx_std_17)
target_compile_options(pwm_pin_test_host_tests PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(pwm_pin_test_host_tests PRIVATE src)
add_test(NAME pwm_pin_test_host_tests COMMAND pwm_pin_test_host_tests)
