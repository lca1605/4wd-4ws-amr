cmake_minimum_required(VERSION 3.20)
project(arm_car_mega_three_motor_test LANGUAGES CXX)

find_program(ARDUINO_CLI_EXECUTABLE arduino-cli
  HINTS "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/bin"
  REQUIRED
)

set(ARDUINO_FQBN "arduino:avr:mega" CACHE STRING "FQBN cua board Arduino")
set(ARDUINO_PORT "/dev/ttyACM0" CACHE STRING "Cong serial dung de nap firmware")
set(ARDUINO_BUILD_DIR "${CMAKE_BINARY_DIR}/arduino-build")
set(ARDUINO_SKETCH_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(ARDUINO_CLI_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli-config.yaml"
  CACHE FILEPATH "Tep cau hinh Arduino CLI cuc bo")
set(ARDUINO_CLI_CACHE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../.tools/arduino-cli/cache"
  CACHE PATH "Cache Arduino CLI cuc bo")

add_custom_target(three_motor_test_compile
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}" "${ARDUINO_SKETCH_DIR}"
  COMMENT "Bien dich firmware test ba dong co BLDC"
  VERBATIM
)

add_custom_target(three_motor_test_upload
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" compile --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --output-dir "${ARDUINO_BUILD_DIR}" "${ARDUINO_SKETCH_DIR}"
  COMMAND "${CMAKE_COMMAND}" -E env "XDG_CACHE_HOME=${ARDUINO_CLI_CACHE_DIR}"
    "${ARDUINO_CLI_EXECUTABLE}" upload --config-file "${ARDUINO_CLI_CONFIG_FILE}"
    --fqbn "${ARDUINO_FQBN}" --port "${ARDUINO_PORT}" --input-dir "${ARDUINO_BUILD_DIR}"
  COMMENT "Bien dich va nap firmware test ba dong co BLDC"
  VERBATIM
)

enable_testing()
add_executable(three_motor_test_host_tests
  tests/three_motor_test_host_tests.cpp
  src/three_motor_controller.cpp
  src/serial_commands.cpp
)
target_compile_features(three_motor_test_host_tests PRIVATE cxx_std_17)
target_compile_options(three_motor_test_host_tests PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(three_motor_test_host_tests PRIVATE src)
add_test(NAME three_motor_test_host_tests COMMAND three_motor_test_host_tests)
