cmake_minimum_required(VERSION 3.16)
project(arm_car_mega_host_tests LANGUAGES CXX)

enable_testing()

add_executable(driver_test_logic_test driver_test_logic_test.cpp)
target_compile_features(driver_test_logic_test PRIVATE cxx_std_17)
target_compile_options(driver_test_logic_test PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(driver_test_logic_test PRIVATE ../arduino_mega_driver_test/src)

add_test(NAME driver_test_logic_test COMMAND driver_test_logic_test)
