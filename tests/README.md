# Các project test Arduino Mega

Thư mục này là vùng `TEST_ONLY` của dự án. Mỗi project dùng để kiểm tra riêng
một đường phần cứng hoặc một nhóm linh kiện; không project nào ở đây là firmware
production và không được copy nguyên sketch vào `arduino_mega_firmware/`.

| Project | Mục đích | Hành vi sau reset |
|---|---|---|
| `arduino_mega_driver_test/` | Test một driver bằng PWM D9 | Tự ramp tới 50% rồi giữ |
| `arduino_mega_four_motor_test/` | Chẩn đoán cũ, hiện chỉ D9 | Tự phát 52% trên D9 |
| `arduino_mega_pwm_pin_test/` | Chọn và đo từng PWM D2–D13 | Tất cả output LOW |
| `arduino_mega_three_motor_test/` | Test ba ZS-X11H đỏ | STOP, chờ lệnh |
| `arduino_mega_yellow_driver_test/` | Test driver vàng trên D9 | STOP, chờ lệnh |
| `arduino_mega_front_steering_test/` | Test lái cầu trước qua HW-039 | STOP, chờ lệnh |
| `arduino_mega_tests/` | Host test logic dùng chung | Không chạy trên board |

Đọc README của đúng project trước khi build hoặc đấu dây. Các script terminal ở
`../scripts/` mặc định compile và upload đúng project nằm trong thư mục này.
Không chạy script upload khi xe chưa được kê chắc hoặc chưa có cách ngắt nguồn
động lực.

Build chỉ kiểm tra code, không upload, ví dụ:

```bash
cd /home/lecongcomputer/ARM_Car
cmake -S tests/arduino_mega_three_motor_test -B tests/arduino_mega_three_motor_test/build
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_host_tests
ctest --test-dir tests/arduino_mega_three_motor_test/build --output-on-failure
cmake --build tests/arduino_mega_three_motor_test/build --target three_motor_test_compile
```

Khi một test đã có bằng chứng phần cứng và được yêu cầu tích hợp, thực hiện đầy
đủ cổng tại [`../MERGE_RULES.md`](../MERGE_RULES.md). Test mới cũng phải được đặt
dưới `tests/`, có README riêng và không được làm thay đổi production ngoài một
yêu cầu merge rõ ràng.
