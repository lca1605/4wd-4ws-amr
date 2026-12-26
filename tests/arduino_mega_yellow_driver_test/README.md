# Firmware test driver BLDC vàng qua PWM D9

Test độc lập cho board vàng theo ảnh pinout đã có. Không thuộc production và
không giả định Hall, speed output, DIR hoặc BRAKE.

Đấu dây:

- Mega D9 → chân `0–5V/PWM input` của driver.
- Mega GND → `Signal GND` của driver.
- Tháo jumper chọn biến trở để dùng external PWM; chọn pad PWM theo đúng silk.
- Không nối chân `5V`, `DIR`, `BRAKE` trong test này.
- Mắc khoảng 10 kΩ từ PWM input xuống Signal GND để tránh kích lúc reset.

Firmware boot ở PWM LOW, không tự chạy; PWM D9 là 1 kHz, giới hạn 50%, watchdog
10 giây. Lệnh `STATUS`/`KEEPALIVE` gia hạn watchdog.

```bash
cmake -S tests/arduino_mega_yellow_driver_test -B tests/arduino_mega_yellow_driver_test/build
cmake --build tests/arduino_mega_yellow_driver_test/build --target yellow_driver_test_host_tests
ctest --test-dir tests/arduino_mega_yellow_driver_test/build --output-on-failure
cmake --build tests/arduino_mega_yellow_driver_test/build --target yellow_driver_test_compile
```

Sau khi xác nhận đúng Mega, cổng và xe kê chắc:

```bash
ARDUINO_PORT=/dev/ttyACM0 ./scripts/yellow_driver_test_terminal.sh
```

Terminal gửi `STOP` khi thoát. Không coi phản hồi serial là bằng chứng motor đã quay.
