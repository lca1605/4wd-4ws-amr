#include <memory>

#include "rclcpp/rclcpp.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("arm_car");
  RCLCPP_INFO(node->get_logger(), "ARM Car ROS 2 production skeleton started");
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
