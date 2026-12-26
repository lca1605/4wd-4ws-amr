# Ngữ cảnh phát triển ARM Car

Trước mọi thay đổi, đọc đầy đủ theo thứ tự:

1. `SYSTEM_CONTEXT.md` — phần cứng, pin và trạng thái tích hợp.
2. `MERGE_RULES.md` — cổng bắt buộc để đưa code test vào production.
3. README của subsystem hoặc firmware test đang tác động.

Repository gồm hai production target phối hợp:

- `arduino_mega_firmware/`: Arduino Mega 2560, hiện là skeleton không điều khiển I/O.
- `ros2_pc/`: ROS 2 Jazzy trên PC, hiện là skeleton node/launch không có protocol.

Mọi project test nằm dưới `tests/`. `tests/arduino_mega_driver_test/` và
`tests/arduino_mega_four_motor_test/` là firmware test
độc lập, không phải production. “Bốn motor” là bốn motor BLDC truyền động, mỗi
bánh xe một motor; chúng tách biệt với hai servo lái cầu trước/sau dùng
JGB37-520 + HW-039/IBT-2. Test bốn motor hiện ở chế độ chẩn đoán D9-only:
D9 tự phát 52% sau reset, D5/D6/D7/D8 giữ LOW và BRAKE/STOP high-impedance.
`tests/arduino_mega_pwm_pin_test/` chọn từng chân PWM D2–D13 ở 40%, boot LOW và timeout
10 giây; D0/D1 bị loại vì là USB Serial. Kết quả thực tế: D2–D5, D7 và D9–D13
hoạt động; D6 và D8 không phát output.
`tests/arduino_mega_three_motor_test/` là test độc lập cho ba ZS-X11H đỏ: PWM 1 kHz
D5/D2/D3 dùng chung duty, speed pulse S đọc tại A8/A11/A14, boot STOP, duty tối
đa 50% và watchdog 10 giây. Đặc tính điện chân S chưa được datasheet công bố nên
phải đo S-G không vượt 5 V trước khi nối Mega.
Test hỗ trợ `RUN D5|D2|D3 <percent>` để chỉ chạy đúng một motor; lệnh này luôn
ép hai PWM còn lại LOW. `RUN <percent>` không kèm chân vẫn chạy đồng thời cả ba.
M3 tạm đổi từ D7 sang D3 sau quan sát D7 kích ngắn lúc reset; mọi chân P vẫn cần
pull-down phần cứng vì firmware không kiểm soát I/O trong bootloader.
Driver vàng có pin map PWM thử riêng `P→D9`, `G→GND Mega`; chưa nối 5V/DIR/BRAKE
và chưa được thêm vào firmware test ba motor.
`tests/arduino_mega_yellow_driver_test/` là test riêng cho board vàng: D9 PWM 1 kHz,
boot LOW, không tự chạy, duty tối đa 50% và watchdog 10 giây.
Pin map bốn driver đề xuất: PWM D5/D2/D3/D9; DIR D22/D23/D24/D25; BRAKE
D26/D27/D28/D29; STOP D30/D31/D32/không có trên board vàng. UART1 D18/D19 và
toàn bộ chân hai servo được giữ riêng.

## Quy tắc bắt buộc

- Chỉ tích hợp đúng module hoặc chức năng người dùng yêu cầu. Không suy diễn rằng
  test của một linh kiện cho phép merge các linh kiện liên quan.
- Trước khi merge, đọc yêu cầu hiện tại và bằng chứng từ firmware test. Nếu thiếu
  thông tin làm thay đổi API, pin, mức logic, safe state hoặc kiến trúc thì hỏi
  lại người dùng trước khi sửa production.
- Không copy nguyên sketch test vào main. Thiết kế API/config trước, rút logic
  cần thiết thành module và viết test production theo `MERGE_RULES.md`.
- `arduino_mega_firmware.ino` và ROS `main.cpp` chỉ khởi tạo, nối dependency và
  quản lý vòng đời; không chứa thuật toán, protocol hay truy cập phần cứng chi tiết.
- Mỗi module có một trách nhiệm chính. Tách cấu hình, I/O phần cứng, logic thuần,
  protocol và ROS adapter khi chúng thay đổi vì các lý do khác nhau.
- Actuator production luôn boot ở safe state và không tự chạy.
- Xóa code thay thế đã hết giá trị; không giữ code chết, implementation song song
  hoặc TODO giả làm module đã tích hợp.
- Dùng `camelCase` cho biến/hàm, `PascalCase` cho type và `kPascalCase` cho constant.
- Comment tiếng Việt giải thích mục đích, đơn vị, invariant và lý do, không diễn
  giải cú pháp hiển nhiên.
- Mỗi thay đổi hành vi cần test phù hợp. Chạy build/test liên quan và báo chính
  xác kiểm tra nào không chạy được.
- Cập nhật `SYSTEM_CONTEXT.md`, README và trạng thái module sau mỗi lần merge.

## Baseline production hiện tại

Arduino Mega:

- `arduino_mega_firmware/arduino_mega_firmware.ino`: `setup()`/`loop()` rỗng an toàn.
- `arduino_mega_firmware/CMakeLists.txt`: target `mega_compile`, `mega_upload`.
- Chưa có module motor, Hall, steering, IMU, safety hoặc PC transport production.

ROS 2:

- `arm_car_driver`: chỉ có executable `arm_car_node`, chưa topic/service/UART.
- `arm_car_bringup`: launch skeleton.
- Chưa có custom interface hoặc protocol PC–Mega production.

Test:

- `tests/arduino_mega_driver_test/`: test PWM D9 1 kHz, tự ramp 0–50% khoảng 5 giây rồi giữ.
- `tests/arduino_mega_four_motor_test/`: hiện test D9-only tự chạy 52% sau reset;
  D5/D6/D7/D8 luôn LOW và chưa phải bằng chứng test đủ bốn motor.
- `tests/arduino_mega_tests/`: hiện chỉ kiểm thử logic của firmware driver test.
- `tests/arduino_mega_pwm_pin_test/`: test từng chân D2–D13 ở 40%, mỗi lần một chân;
  D6 và D8 đã được loại khỏi lựa chọn điều khiển motor.
- `tests/arduino_mega_front_steering_test/`: test độc lập servo lái cầu trước qua
  HW-039; boot STOP, duty tới 100%, hỗ trợ chạy theo thời gian hoặc số xung
  encoder. Encoder C1/C2 dùng D20/D21; R_IS/L_IS hiện chưa nối. Lệnh STEP không
  có timeout nếu encoder mất xung.
- `tests/arduino_mega_three_motor_test/`: test ba driver đỏ, chưa upload/chạy phần cứng;
  không dùng DIR/BRAKE/STOP và không đọc trực tiếp Ha/Hb/Hc.

## Lệnh kiểm tra chuẩn

```bash
cd /home/lecongcomputer/ARM_Car
cmake -S tests/arduino_mega_tests -B tests/arduino_mega_tests/build
cmake --build tests/arduino_mega_tests/build
ctest --test-dir tests/arduino_mega_tests/build --output-on-failure

cmake -S arduino_mega_firmware -B arduino_mega_firmware/build
cmake --build arduino_mega_firmware/build --target mega_compile

cmake -S tests/arduino_mega_driver_test -B tests/arduino_mega_driver_test/build
cmake --build tests/arduino_mega_driver_test/build --target driver_test_compile

cmake -S tests/arduino_mega_four_motor_test -B tests/arduino_mega_four_motor_test/build
cmake --build tests/arduino_mega_four_motor_test/build --target four_motor_test_host_tests
ctest --test-dir tests/arduino_mega_four_motor_test/build --output-on-failure
cmake --build tests/arduino_mega_four_motor_test/build --target four_motor_test_compile

cmake -S tests/arduino_mega_three_motor_test -B tests/arduino_mega_three_motor_test/build
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_host_tests
ctest --test-dir tests/arduino_mega_three_motor_test/build --output-on-failure
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_compile
```

```bash
cd /home/lecongcomputer/ARM_Car/ros2_pc
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install
colcon test
colcon test-result --verbose
```

Không flash Arduino, reset board hoặc điều khiển cơ cấu chỉ để kiểm tra code.
