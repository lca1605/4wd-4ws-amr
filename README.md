# 4WD–4WS AMR

Nền tảng **Autonomous Mobile Robot** sử dụng bốn động cơ truyền động độc lập
(4WD), hai cầu lái chủ động (4WS), Arduino Mega 2560 cho I/O thời gian thực và
ROS 2 Jazzy trên máy tính điều khiển.

> Dự án đang trong giai đoạn kiểm thử linh kiện. Firmware production và ROS 2
> hiện mới là skeleton an toàn; các project test không được xem là code xe hoàn
> chỉnh và không tự động được merge vào production.

## Kiến trúc hệ thống

```text
PC / ROS 2 Jazzy
       |
       | USB CDC 115200 (protocol production chưa chốt)
       v
Arduino Mega 2560
       |-- 4 driver BLDC --------> 4 motor truyền động, mỗi bánh một motor
       |-- 2 x HW-039/IBT-2 -----> servo lái cầu trước và cầu sau
       |                            (JGB37-520 12 V, 37 RPM)
       `-- UART1 ----------------> BNO055
```

Phần cứng truyền động hiện gồm ba driver đỏ ZS-X11H và một driver vàng khác
revision. Hai servo lái là hai cụm độc lập với motor kéo bánh; mỗi cụm dùng một
JGB37-520 và một cầu H HW-039/IBT-2.

Thông số, pin map đề xuất, mức độ xác nhận và các rủi ro còn mở được duy trì tại
[SYSTEM_CONTEXT.md](SYSTEM_CONTEXT.md).

## Trạng thái hiện tại

| Thành phần | Trạng thái |
|---|---|
| Firmware Arduino Mega production | Skeleton build được, không điều khiển I/O |
| ROS 2 production | Node và launch skeleton, chưa có protocol PC–Mega |
| 3 driver ZS-X11H đỏ | Có firmware test riêng, chưa merge production |
| Driver BLDC vàng | Có firmware test PWM D9 riêng, chưa merge production |
| Servo lái cầu trước | Có firmware test HW-039 + encoder, chưa merge production |
| Servo lái cầu sau | Chưa có firmware test hoàn chỉnh |
| BNO055 | Đã xác định phần cứng, chưa có module production |
| Safety/controller | Chưa tích hợp production |

## Cấu trúc repository

```text
.
├── arduino_mega_firmware/             # Firmware production skeleton
├── ros2_pc/                            # ROS 2 Jazzy production skeleton
├── tests/                              # Toàn bộ firmware và host test độc lập
│   ├── arduino_mega_driver_test/       # Test một PWM driver trên D9
│   ├── arduino_mega_pwm_pin_test/      # Kiểm tra từng chân PWM Mega
│   ├── arduino_mega_three_motor_test/  # Test ba driver ZS-X11H đỏ
│   ├── arduino_mega_yellow_driver_test/ # Test riêng driver vàng
│   ├── arduino_mega_four_motor_test/   # Project chẩn đoán cũ, hiện D9-only
│   ├── arduino_mega_front_steering_test/ # Test servo lái cầu trước
│   └── arduino_mega_tests/             # Host tests dùng chung hiện có
├── scripts/                            # Terminal, compile và upload test
├── docs/                               # Tài liệu kết nối phần cứng
├── SYSTEM_CONTEXT.md                   # Nguồn ngữ cảnh phần cứng trung tâm
├── MERGE_RULES.md                      # Cổng tích hợp test → production
└── AGENTS.md                           # Quy tắc làm việc trong repository
```

## Yêu cầu môi trường

- Ubuntu 24.04 hoặc môi trường Linux tương đương.
- ROS 2 Jazzy tại `/opt/ros/jazzy`.
- CMake 3.20 trở lên cho các project Arduino test.
- Arduino CLI cùng core `arduino:avr`.
- Arduino Mega 2560 R3.
- Quyền truy cập USB serial, thường qua nhóm `dialout`.

Repository không lưu toolchain cục bộ, thư mục build hoặc ROS 2
`build/install/log`.

## Build firmware production

Firmware production boot ở trạng thái không điều khiển I/O:

```bash
cmake -S arduino_mega_firmware -B arduino_mega_firmware/build
cmake --build arduino_mega_firmware/build --target mega_compile
```

Lệnh trên chỉ compile, không flash Arduino.

## Build ROS 2

```bash
cd ros2_pc
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install
colcon test
colcon test-result --verbose
```

Chạy skeleton sau khi build:

```bash
source install/setup.bash
ros2 launch arm_car_bringup car.launch.py
```

## Firmware test phần cứng

Mỗi project test có README, pin map, protocol terminal và checklist an toàn riêng.
Ví dụ build test ba driver đỏ:

```bash
cmake -S tests/arduino_mega_three_motor_test -B tests/arduino_mega_three_motor_test/build
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_host_tests
ctest --test-dir tests/arduino_mega_three_motor_test/build --output-on-failure
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_compile
```

Danh mục test nằm tại [tests](tests/README.md). Các script trong
[scripts](scripts/README.md) có thể compile và upload firmware test tương ứng.
Chỉ chạy chúng sau khi đã đọc README của đúng project test.

## Quy trình tích hợp

Code test không được copy trực tiếp vào firmware chính. Mỗi module phải đi qua:

```text
Yêu cầu rõ ràng
  → test và bằng chứng phần cứng
  → chốt API/Config
  → module production độc lập
  → unit test + compile test
  → kiểm tra pin/timer/UART/safe state
  → merge và cập nhật tài liệu
```

Quy tắc đầy đủ nằm trong [MERGE_RULES.md](MERGE_RULES.md).

## An toàn

- Không upload/reset firmware test khi bánh xe chạm đất.
- Luôn kê xe chắc chắn và chuẩn bị phương án ngắt nguồn động lực.
- Một số firmware test cũ có hành vi auto-run sau reset; đọc README trước khi mở
  cổng serial vì thao tác này có thể reset Mega.
- Không cấp motor hoặc cơ cấu lái từ chân 5 V của Arduino Mega.
- Không nối tín hiệu chưa đo mức điện áp vào Mega; đặc biệt phải kiểm tra các
  output `S/SC`, Hall và encoder.
- Firmware production phải boot ở safe state và chỉ chạy sau lệnh hợp lệ.

## Tài liệu chính

- [Ngữ cảnh hệ thống và pin map](SYSTEM_CONTEXT.md)
- [Quy trình merge module](MERGE_RULES.md)
- [Hồ sơ phần cứng/USB](docs/hardware.md)
- [Arduino production skeleton](arduino_mega_firmware/README.md)
- [ROS 2 production skeleton](ros2_pc/README.md)
- [Các script test](scripts/README.md)

## Roadmap gần

1. Hoàn tất kiểm thử ba driver đỏ và driver vàng.
2. Chốt API production cho bốn motor truyền động.
3. Hoàn tất phản hồi vị trí và giới hạn an toàn cho hai servo lái.
4. Tích hợp BNO055, watchdog, e-stop và fault aggregation.
5. Chốt protocol PC–Mega rồi xây dựng ROS 2 hardware/control interface.

## License

Repository hiện chưa công bố license mã nguồn. Không mặc định xem code là
open-source cho tới khi có file `LICENSE` chính thức.
