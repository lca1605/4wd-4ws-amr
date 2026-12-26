# Hồ sơ phần cứng

Danh mục linh kiện, thông số điện, trạng thái xác nhận và pin map tích hợp được
duy trì tập trung tại [`SYSTEM_CONTEXT.md`](../SYSTEM_CONTEXT.md). File này chỉ
giữ thông tin kết nối PC/USB và không nhân đôi pin map để tránh sai lệch.

## Bộ điều khiển cấp thấp

| Thuộc tính | Giá trị |
|---|---|
| Board | Arduino Mega 2560 R3 |
| Vi điều khiển | ATmega2560, 16 MHz, 5 V |
| Kết nối USB | CDC ACM tích hợp board |
| Cổng Linux đang dùng | `/dev/ttyACM0` |
| Cổng ổn định | `/dev/serial/by-id/usb-Arduino__www.arduino.cc__0042_75834353031351219201-if00` |

FQBN dùng để biên dịch là `arduino:avr:mega`.

## Đường điều khiển

USB CDC kết nối trực tiếp Arduino Mega. Cổng và mức 115200-8-N-1 là cấu hình dự
kiến cho transport sau này; production hiện chưa mở UART hoặc có protocol.

```text
ROS 2 -> /dev/ttyACM0 -> USB CDC -> Arduino Mega -> PWM/GPIO -> linh kiện
ROS 2 <- /dev/ttyACM0 <- USB CDC <- Arduino Mega <- encoder/ADC/sensor
```

Firmware production hiện là skeleton không điều khiển I/O. ROS 2 cũng chỉ có node
rỗng; protocol chỉ được thiết kế sau khi API các module cấp thấp đã được merge.

## Lưu ý firmware test

Firmware cô lập `tests/arduino_mega_driver_test/` dùng D9, PWM 1 kHz và hiện tự ramp
0–50% sau reset rồi giữ liên tục. Đây là hành vi `TEST_ONLY`, không phải pin map
hay chính sách boot của firmware xe chính.

## Nhận diện cổng trên Linux

Tên `/dev/ttyACM0` có thể đổi khi cắm thêm thiết bị USB serial. Có thể kiểm tra bằng:

```bash
ls -l /dev/serial/by-id/
dmesg --follow
```

Tài khoản chạy ROS cần quyền truy cập cổng serial, thường thông qua nhóm `dialout`:

```bash
sudo usermod -aG dialout "$USER"
```

Đăng xuất/đăng nhập lại sau khi đổi nhóm. Nên dùng đường dẫn ổn định trong `/dev/serial/by-id/` cho cấu hình lâu dài thay vì phụ thuộc hoàn toàn vào `ttyACM0`.

Danh sách cấu hình chưa biết được duy trì tại mục “Việc cần xác nhận” trong
[`SYSTEM_CONTEXT.md`](../SYSTEM_CONTEXT.md).
