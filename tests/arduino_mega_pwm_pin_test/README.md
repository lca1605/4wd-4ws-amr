# Firmware test lựa chọn chân PWM D2–D13

Firmware `TEST_ONLY` cho Arduino Mega 2560, dùng để tìm chân PWM còn hoạt động
sau khi D6 được xác nhận không phát output trong thử nghiệm thực tế.

## Kết quả thử phần cứng 2026-12-01

- Hoạt động ở duty 40%: D2, D3, D4, D5, D7, D9, D10, D11, D12 và D13.
- Không hoạt động trong cùng phép thử: D6 và D8. Không dùng hai chân này cho
  motor cho đến khi có chẩn đoán phần cứng khác.
- Pin map PWM bốn motor được đề xuất tiếp theo là D5, D2, D7 và D3. Đây mới là
  lựa chọn chân dựa trên phép thử từng ngõ ra, chưa phải bằng chứng bốn motor đã
  chạy đồng thời.

- Boot/reset: D2–D13 đều LOW, không tự chạy.
- `PIN n`: chỉ chân `n` phát PWM 40%; mọi chân D2–D13 khác LOW.
- Tự STOP sau 10 giây nếu không nhận `PIN` hoặc `STATUS`.
- `STOP`: tất cả D2–D13 LOW ngay.
- D0/D1 không được test vì là RX0/TX0 của USB Serial và không phải PWM phần cứng.
- Tần số `analogWrite` phụ thuộc timer, khoảng 490 Hz hoặc 980 Hz, đều nằm trong
  dải 50 Hz–20 kHz của chân `P` trên ZS-X11H.

Build/test:

```bash
cmake -S tests/arduino_mega_pwm_pin_test -B tests/arduino_mega_pwm_pin_test/build
cmake --build tests/arduino_mega_pwm_pin_test/build --target pwm_pin_test_host_tests
ctest --test-dir tests/arduino_mega_pwm_pin_test/build --output-on-failure
cmake --build tests/arduino_mega_pwm_pin_test/build --target pwm_pin_test_compile
```

Sau khi đã xác nhận đúng Mega/cổng và kê xe chắc chắn:

```bash
cmake --build tests/arduino_mega_pwm_pin_test/build --target pwm_pin_test_upload
./scripts/pwm_pin_test_terminal.sh
```

`pwm_pin_test_terminal.sh` mặc định tự compile và nạp lại firmware test này trước
khi mở serial. Có thể đặt `SKIP_FIRMWARE_UPLOAD=1` chỉ khi chắc chắn firmware
trên Mega đã đúng protocol `PIN n`.

Không chuyển dây `P` khi một chân đang phát PWM; nhập `stop` trước, chuyển dây,
sau đó nhập số chân mới. Script luôn gửi `STOP` khi thoát.
