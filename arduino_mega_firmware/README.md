# Arduino Mega production skeleton

Đây là firmware production của ARM Car. Hiện tại project chỉ là baseline an
toàn và build được: `setup()`/`loop()` không cấu hình hay điều khiển I/O.

Không đưa trực tiếp sketch thử linh kiện vào thư mục này. Mỗi module chỉ được
thêm sau khi vượt quy trình trong [`../MERGE_RULES.md`](../MERGE_RULES.md).

Kiến trúc mục tiêu khi có module được duyệt:

```text
arduino_mega_firmware/
├── arduino_mega_firmware.ino  # Chỉ khởi tạo, nối module và quản lý vòng đời
└── src/
    └── <module>/              # API, config, implementation của một trách nhiệm
```

Build, không nạp board:

```bash
cd /home/lecongcomputer/ARM_Car
cmake -S arduino_mega_firmware -B arduino_mega_firmware/build
cmake --build arduino_mega_firmware/build --target mega_compile
```

Target `mega_upload` tồn tại nhưng chỉ dùng khi người dùng yêu cầu nạp và đã xác
nhận đúng board, cổng USB cùng trạng thái an toàn của xe.
