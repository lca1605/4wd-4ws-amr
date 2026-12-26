# ROS 2 production skeleton

Workspace ROS 2 hiện chỉ chứa baseline build/launch được:

```text
ros2_pc/src/
├── arm_car_driver/   # Node rỗng `arm_car_node`
└── arm_car_bringup/  # Launch node production
```

Chưa có topic, service, message riêng, UART hay protocol production. Các phần đó
chỉ được thêm khi module Arduino tương ứng và API hệ thống vượt quy trình trong
[`../MERGE_RULES.md`](../MERGE_RULES.md).

```bash
cd /home/lecongcomputer/ARM_Car/ros2_pc
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install
source install/setup.bash
ros2 launch arm_car_bringup car.launch.py
```

`main.cpp` chỉ quản lý vòng đời ROS. Khi có module mới, logic thuần, transport và
ROS adapter phải là các thành phần riêng; callback không được chứa thuật toán xe.
