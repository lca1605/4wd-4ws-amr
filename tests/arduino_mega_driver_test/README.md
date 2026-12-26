# Firmware test một driver trên D9

Sketch này tách biệt với firmware xe tích hợp. Nó chỉ phát PWM 1 kHz trên D9
của Arduino Mega và không điều khiển DIR, ENABLE, Hall, servo hoặc IMU.

Hành vi hiện tại:

- Mỗi lần cấp nguồn/reset, D9 tự ramp từ 0% lên 50,0% trong khoảng 5 giây.
- Sau ramp, firmware giữ 50,0% liên tục và không tự dừng.
- Lệnh `STOP` đưa D9 về LOW; reset sẽ bắt đầu tự chạy lại.
- Lệnh `RUN` thủ công vẫn bị giới hạn 50,0% và 10000 ms.
- Lệnh sai và dòng serial quá dài đều dừng output.

## Nối dây tối thiểu

- D9 -> input PWM của driver, chỉ khi input chấp nhận logic 5 V.
- GND Mega -> GND tín hiệu driver.
- Nên thêm điện trở kéo xuống 10 kOhm từ input PWM xuống GND.

Nếu driver nhận điện áp analog thay vì PWM logic, không nối D9 trực tiếp; cần
mạch lọc RC và có thể cần mạch đổi mức/đệm theo datasheet driver.

## Build và nạp

```bash
cmake -S tests/arduino_mega_driver_test -B tests/arduino_mega_driver_test/build
cmake --build tests/arduino_mega_driver_test/build --target driver_test_compile
cmake --build tests/arduino_mega_driver_test/build --target driver_test_upload
```

Giao thức USB serial 115200 baud: `RUN,<duty_permille>,<duration_ms>`, `STOP`,
`STATUS`. Ví dụ `RUN,50,500` phát 5,0% trong tối đa 500 ms.

Sau khi đã nạp đúng sketch và kiểm tra đấu dây, mở terminal bằng:

```bash
./scripts/driver_test_terminal.sh
```

Script mặc định tự compile và nạp lại firmware test này trước khi mở terminal.
Có thể đặt `SKIP_FIRMWARE_UPLOAD=1` chỉ khi chắc chắn Mega đang chạy đúng sketch.

Trong terminal, `run 5.0 500` tương ứng duty 5,0% trong 500 ms. Script gửi
`STOP` khi thoát; nhấn reset sẽ tự chạy lại. Firmware này có chủ ý tự khởi động
motor nên chỉ dùng khi bánh đã được kê chắc và có phương tiện ngắt nguồn động lực.
