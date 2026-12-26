from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    """Khởi động skeleton; module chỉ được thêm sau khi vượt cổng merge."""
    arm_car = Node(
        package="arm_car_driver",
        executable="arm_car_node",
        name="arm_car",
        output="screen",
    )

    return LaunchDescription([arm_car])
