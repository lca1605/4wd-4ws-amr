# Script test phần cứng

Các terminal test sau mặc định compile và nạp đúng firmware tương ứng trước khi
mở USB Serial:

| Script | Firmware được nạp |
|---|---|
| `d9_pwm_terminal.sh` | `tests/arduino_mega_four_motor_test` |
| `four_motor_test_terminal.sh` | `tests/arduino_mega_four_motor_test` |
| `driver_test_terminal.sh` | `tests/arduino_mega_driver_test` |
| `pwm_pin_test_terminal.sh` | `tests/arduino_mega_pwm_pin_test` |
| `front_steering_test_terminal.sh` | `tests/arduino_mega_front_steering_test` |
| `three_motor_test_terminal.sh` | `tests/arduino_mega_three_motor_test` |
| `yellow_driver_test_terminal.sh` | `tests/arduino_mega_yellow_driver_test` |

Chỉ định cổng bằng `ARDUINO_PORT=/dev/ttyACM0` hoặc đường dẫn `/dev/serial/by-id`.
Để mở terminal mà không nạp lại, dùng `SKIP_FIRMWARE_UPLOAD=1`; tùy chọn này có
thể làm terminal lệch protocol với firmware đang nằm trên Mega.

`servo_terminal.sh` là script cũ và không dùng cho HW-039. Test cầu trước dùng
`front_steering_test_terminal.sh`; script chỉ nhận lệnh có thời gian và luôn gửi
`STOP` khi thoát.
