# Firmware test ba động cơ BLDC ZS-X11H

Project `TEST_ONLY` điều khiển đồng thời ba driver đỏ ZS-X11H bằng cùng một duty
trên Arduino Mega 2560. Project không thuộc firmware production, không điều khiển
driver vàng, DIR, BRAKE, STOP, servo hoặc ROS 2.

## Đấu dây

| Driver | `P` PWM từ Mega | `S/SC` về Mega | `G` |
|---|---:|---:|---|
| M1_RED | D5 | A8 | GND Mega |
| M2_RED | D2 | A11 | GND Mega |
| M3_RED | D3 | A14 | GND Mega |

- Không nối chân `5V` tachometer của driver vào Mega.
- Chuyển đúng jumper/cầu hàn sang external PWM và đặt biến trở xanh theo hướng
  dẫn đúng revision board.
- Datasheet chỉ gọi `S/SC` là speed pulse output dự phòng, không công bố điện áp,
  kiểu push-pull/open-collector hoặc số xung/vòng. Trước khi nối `S` vào Mega,
  phải đo `S-G` và xác nhận không vượt quá 5 V. Firmware mặc định dùng `INPUT`,
  không bật pull-up nội.
- Ba PWM D5/D2/D3 cùng thuộc Timer3, chạy 1 kHz, biên độ logic 0–5 V và cùng
  duty. D6/D8 không được dùng vì
  đã thất bại trong phép thử output thực tế.
- D3 tạm thay D7 trong test này sau khi người dùng quan sát motor nối D7 bị kích
  ngắn trong lúc upload/reset. Đổi pin không loại bỏ khoảng high-impedance của
  bootloader; vẫn cần điện trở kéo xuống 10 kOhm từ `P` tới `G` trên từng driver.

## Hành vi an toàn

- Khi firmware bắt đầu chạy, D5, D2, D3 được đặt LOW và không tự chạy. Trong
  khoảng reset/bootloader, chân Mega vẫn high-impedance nên phải có pull-down P-G.
- Duty tối đa mặc định 50,0%.
- Watchdog 10 giây tính từ lệnh chuyển động/`STATUS`/`KEEPALIVE`; hết hạn sẽ STOP.
- `STOP` đưa cả ba PWM LOW ngay. DIR/BRAKE/STOP của driver phải để rời vì polarity
  chưa được xác nhận.
- Dữ liệu `S` chỉ là xung điện quan sát được, không chứng minh hướng quay hay
  motor vận hành cơ khí đúng.

## Serial 115200 baud

```text
RUN <percent>
RUN D5|D2|D3 <percent>
RAMP <percent> <duration_ms>
STOP
STATUS
KEEPALIVE
HELP
```

Ví dụ `RUN 20.5` áp cùng duty 20,5% cho ba chân P. `RUN D5 20.5` đưa D2 và D3
về LOW rồi chỉ chạy motor nối D5 ở 20,5%; `RUN D2 0` dừng toàn bộ. Chỉ D5, D2
và D3 hợp lệ, chân khác bị từ chối. `RAMP 40.0 5000` ramp đồng thời cả ba từ
duty hiện tại lên 40% trong 5 giây. `STATUS` in duty riêng của từng output,
watchdog, tổng số xung S, tần số xung gần nhất và mức logic của từng driver.

## Build và test

```bash
cmake -S tests/arduino_mega_three_motor_test -B tests/arduino_mega_three_motor_test/build
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_host_tests
ctest --test-dir tests/arduino_mega_three_motor_test/build --output-on-failure
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_compile
```

Không upload chỉ để kiểm tra code. Khi đã xác nhận đúng Mega/cổng, đo mức `S`, kê
chắc xe và chuẩn bị ngắt nguồn động lực, người vận hành mới chạy:

```bash
ARDUINO_PORT=/dev/ttyACM0 ./scripts/three_motor_test_terminal.sh
```

Script compile/upload đúng sketch rồi mới mở terminal và luôn gửi `STOP` khi
thoát. `SKIP_FIRMWARE_UPLOAD=1` chỉ dùng khi chắc chắn Mega đã có đúng protocol.
