cmake_minimum_required(VERSION 3.8)
project(arm_car_driver)

# Xuất lệnh biên dịch để VS Code dùng đúng include path và macro của ROS 2.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)

add_executable(arm_car_node src/main.cpp)
target_compile_features(arm_car_node PRIVATE cxx_std_17)
ament_target_dependencies(arm_car_node rclcpp)

install(TARGETS arm_car_node DESTINATION lib/${PROJECT_NAME})

ament_package()
