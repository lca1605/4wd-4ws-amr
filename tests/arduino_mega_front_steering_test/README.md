# Firmware test servo lái cầu trước

Firmware `TEST_ONLY` cho một JGB37-520 qua HW-039/IBT-2. Project không thuộc
production, không điều khiển bốn BLDC và không tự chạy sau boot/reset.

## Pin test

| Chức năng | Mega | HW-039/motor |
|---|---:|---|
| PWM nhánh R | D44 | RPWM |
| PWM nhánh L | D45 | LPWM |
| Enable R | D34 | R_EN |
| Enable L | D35 | L_EN |
| Encoder kênh 1 | D20 | C1 |
| Encoder kênh 2 | D21 | C2 |
| Current sense | Chưa nối | R_IS/L_IS |

Motor `M1/M2` nối `M+/M-`; encoder VCC dùng 5 V sau khi xác nhận đúng mức và
toàn bộ GND phải chung. Nguồn 12 V cấp vào `B+/B-`, không cấp motor từ Mega.

## Hành vi an toàn

- Boot/reset: RPWM, LPWM, R_EN, L_EN đều LOW; không tự chạy.
- Duty cho phép toàn dải `0.1..100.0%`; lệnh thời gian không còn giới hạn trên.
- `MOVE` dừng khi hết thời gian; `STEP` dừng khi encoder đạt đủ số xung yêu cầu.
- Trước khi đổi nhánh PWM, firmware STOP cả hai nhánh.
- Vì R_IS/L_IS chưa nối, firmware chưa phát hiện quá dòng hoặc kẹt cơ khí.
- Encoder chỉ cho vị trí tương đối; lệnh `ZERO` không tìm được center cơ khí.
- `STEP` không có timeout. Nếu encoder mất xung, cơ cấu tiếp tục chạy tới khi có
  `STOP` hoặc bị ngắt nguồn.

## Protocol USB Serial 115200

```text
MOVE R <duration_ms> <percent>
MOVE L <duration_ms> <percent>
STEP R <steps> <percent>
STEP L <steps> <percent>
STOP
STATUS
ZERO
HELP
```

`R` và `L` là tên nhánh `RPWM/LPWM`, chưa khẳng định chiều trái/phải vật lý.
Ví dụ `MOVE R 200 10` chạy RPWM 10% trong 200 ms. `STEP L 100 40` chạy LPWM
40% cho tới khi encoder thay đổi đủ 100 count. Chỉ dùng `STEP` sau khi đã xác
nhận `encoder_count` thay đổi đúng khi quay trục.

## Build và test

```bash
cmake -S tests/arduino_mega_front_steering_test -B tests/arduino_mega_front_steering_test/build
cmake --build tests/arduino_mega_front_steering_test/build --target front_steering_test_host_tests
ctest --test-dir tests/arduino_mega_front_steering_test/build --output-on-failure
cmake --build tests/arduino_mega_front_steering_test/build --target front_steering_test_compile
```

Chỉ upload sau khi xác nhận đúng Mega/cổng, cầu trước kê tự do, có giới hạn cơ
khí và có thể ngắt nguồn 12 V ngay:

```bash
ARDUINO_PORT=/dev/ttyACM0 ./scripts/front_steering_test_terminal.sh
```
