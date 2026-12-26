# Firmware test đồng thời bốn motor

Project `TEST_ONLY` này điều khiển cùng một duty cho bốn driver BLDC trên Arduino
Mega 2560. Nó tách hoàn toàn khỏi `arduino_mega_firmware/` và `ros2_pc/`, không
dùng Hall, không đổi chiều và không phải code production.

## Trạng thái chẩn đoán D9 hiện tại

- D9 được dùng thay D6 để loại trừ khả năng chân D6 hỏng. Chân `P` của ZS-X11H
  phải được chuyển sang D9, vẫn chọn external PWM
  và nối chung GND.
- Chỉ D9 được enable; D5, D6, D7 và D8 luôn giữ LOW.
- `BRAKE/STOP` không đấu dây và firmware giữ các chân đó high-impedance.
- Xe được xác nhận đã kê chắc và có phương án ngắt nguồn động lực.
- Đây là chế độ chẩn đoán chủ ý nguy hiểm: sau boot/reset, D9 tự phát PWM khoảng
  490 Hz ở 52%; D5/D6/D7/D8 vẫn LOW. Duty này được hiệu chỉnh từ phép đo 3,7 V
  tại 80% để đồng hồ DC hiển thị giá trị trung bình xấp xỉ 2,4 V.
- Trong lúc MCU reset hoặc bootloader chạy, D9 tạm LOW rồi tự trở lại 52% khi
  sketch bắt đầu. Không thể duy trì PWM trong chính khoảng reset.
- Firmware tự làm mới watchdog nên không cần terminal để giữ D9 chạy. Lệnh
  `STOP` vẫn đưa D9 về LOW; reset sau đó sẽ tự chạy lại.

Không upload/reset khi bánh chạm đất. Trước lần chạy đầu, kê xe chắc chắn, chuẩn
bị phương án ngắt nguồn động lực và xác nhận đúng cổng serial.

## Cấu trúc

```text
arduino_mega_four_motor_test/
├── CMakeLists.txt
├── README.md
├── arduino_mega_four_motor_test.ino
├── src/
│   ├── four_motor_test_config.hpp
│   ├── four_motor_controller.hpp/.cpp
│   ├── four_motor_output.hpp/.cpp
│   └── serial_commands.hpp/.cpp
└── tests/
    └── four_motor_test_host_tests.cpp
```

D9 dùng `analogWrite` trên Timer2B, khoảng 490 Hz và giá trị compare 133/255 cho
duty xấp xỉ 52%. Timer3/4 chỉ giữ các chân D5–D8 ở LOW trong chế độ này.

## Lệnh serial

USB Serial chạy 115200 baud:

```text
RUN <percent>
RAMP <percent> <duration_ms>
STOP
STATUS
HELP
```

Duty nhận một chữ số thập phân, hiện giới hạn `0.0..80.0%` để thử ngưỡng PWM
của driver. Ramp hợp lệ
`100..10000 ms`, chạy không chặn. Trong cấu hình chẩn đoán auto-run hiện tại,
firmware tự làm mới watchdog để D9 tiếp tục 52% khi không có terminal.

Mở terminal để xem trạng thái hoặc gửi `STOP`:

```bash
ARDUINO_PORT=/dev/serial/by-id/usb-Arduino__www.arduino.cc__0042_75834353031351219201-if00 \
./scripts/four_motor_test_terminal.sh
```

Khi script thoát hoặc nhận Ctrl+C, trap luôn gửi `STOP`. Nếu không mở terminal,
D9 vẫn tự chạy; phải cắt nguồn động lực hoặc mở terminal gửi `STOP` để dừng.

`STATUS` chỉ báo trạng thái lệnh/output của Mega, không chứng minh motor thật sự
đã quay và không phải phản hồi tốc độ Hall.

## Build và host test

```bash
cmake -S tests/arduino_mega_four_motor_test -B tests/arduino_mega_four_motor_test/build
cmake --build tests/arduino_mega_four_motor_test/build --target four_motor_test_host_tests
ctest --test-dir tests/arduino_mega_four_motor_test/build --output-on-failure
cmake --build tests/arduino_mega_four_motor_test/build --target four_motor_test_compile
```

Target upload chỉ dùng sau khi người dùng xác nhận phần cứng và cổng:

```bash
cmake --build tests/arduino_mega_four_motor_test/build --target four_motor_test_upload
```

Terminal tương tác:

```bash
./scripts/four_motor_test_terminal.sh
```

Terminal D9 đơn giản, chỉ cần nhập trực tiếp phần trăm:

```bash
./scripts/d9_pwm_terminal.sh
```

Hai script terminal trên mặc định tự compile và nạp lại đúng firmware
`arduino_mega_four_motor_test` trước khi mở serial. Vì vậy firmware `PIN n` của
project test chân PWM không còn bị nhầm với lệnh `RUN <percent>`. Chỉ khi đã chắc
firmware đúng mới dùng `SKIP_FIRMWARE_UPLOAD=1` để bỏ qua bước nạp.

Ví dụ nhập `20`, `52.5` hoặc `80`. Có thể dùng `status`, `stop`, `help` và `q`.
Script gửi `STOP` nhiều lần khi vừa mở cổng để đưa D9 về LOW sau reset, đồng thời
luôn gửi `STOP` khi thoát hoặc nhấn Ctrl+C. Do sketch hiện tự chạy sau reset,
output vẫn có thể hoạt động rất ngắn trước khi Mega nhận được lệnh `STOP`. Nếu
firmware không trả dòng serial, script chỉ cảnh báo và không tự hủy lệnh `RUN`;
người dùng vẫn có thể đo output rồi nhập `stop` để dừng.

Có thể chỉ định cổng bằng `ARDUINO_PORT=/dev/ttyACM0`. Script gửi `STOP` khi
thoát bình thường hoặc nhận Ctrl+C.

## Checklist bắt buộc trước upload/chạy

- Xác nhận đúng Arduino Mega 2560 và cổng `/dev/ttyACM*`/`by-id`.
- Xác nhận bốn chân PWM thực tế và motor nào dùng driver vàng.
- Xác nhận jumper/pad external PWM trên từng revision driver.
- Xác nhận polarity và safe/run level của `BRAKE`, `STOP`; driver vàng không được
  giả định có `STOP` hoặc Hall.
- Kiểm tra chung GND tín hiệu, mức logic PWM và nguồn động lực tách phù hợp.
- Kê xe chắc chắn, bánh không chạm đất và có ngắt nguồn động lực khẩn cấp.

Sau khi test thật đạt, chỉ ghi bằng chứng và chuyển trạng thái thành
`TESTED_NOT_MERGED`; không copy project này vào production.
