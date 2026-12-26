# Quy tắc tích hợp module ARM Car

Mục tiêu của quy trình này là giữ firmware production và ROS 2 luôn build được,
an toàn và không chứa code thử nghiệm hoặc API chưa được chốt.

## Hai vùng code

- **Test độc lập**: sketch/tool dùng để xác nhận một linh kiện thật. Code có thể
  tối ưu cho đo đạc và debug, nhưng phải ghi rõ chân, điện áp, lệnh chạy và rủi ro.
- **Production**: chỉ chứa module đã vượt đủ cổng tích hợp. Không copy nguyên
  sketch test vào production; phải rút ra logic, cấu hình và API tối thiểu.

Toàn bộ test độc lập nằm dưới `tests/`; ví dụ
`tests/arduino_mega_driver_test/`. `arduino_mega_firmware/` và `ros2_pc/src/`
là production. Không đặt firmware test mới ở root repository.

## Cổng merge bắt buộc

Mỗi lần người dùng yêu cầu tích hợp một linh kiện hoặc một nhóm chức năng, thực
hiện đúng thứ tự sau:

1. **Đọc yêu cầu hiện tại**: xác định chính xác chức năng được phép đưa vào
   production, input/output, đơn vị, giới hạn và hành vi khi lỗi. Nếu còn điểm có
   thể làm thay đổi API, pin, an toàn hoặc kiến trúc thì hỏi lại trước khi sửa.
2. **Đọc test nguồn**: chỉ đọc firmware test, log, phép đo và ghi chú thuộc đúng
   linh kiện đang được yêu cầu. Không tự kéo thêm chức năng lân cận.
3. **Chốt bằng chứng**: test phải build được và đã có bằng chứng chạy trên phần
   cứng cho các đường chính, trạng thái dừng và lỗi quan trọng. Ghi bằng chứng và
   giới hạn chưa kiểm tra trong README của test hoặc hồ sơ tích hợp.
4. **Thiết kế API trước**: mô tả API public, đơn vị, miền giá trị, lỗi trả về,
   trạng thái an toàn và ownership tài nguyên trước khi copy logic. API không
   được để lộ chi tiết sketch test nếu phần còn lại của hệ thống không cần biết.
5. **Tách module production**: cấu hình chân/tham số, driver phần cứng, logic
   thuần và orchestration nằm ở các file có trách nhiệm rõ. Không dùng global
   mutable state nếu có thể tránh. Không để thuật toán trong `main`, `setup()` hay
   `loop()`.
6. **Viết test production**: logic độc lập phần cứng phải có host unit test; phần
   I/O phải có compile test và checklist test phần cứng. Test cũ chỉ giữ lại nếu
   nó vẫn bảo vệ đúng hành vi của API production.
7. **Tích hợp tối thiểu**: entrypoint chỉ khởi tạo, nối dependency và gọi
   `update/poll`. ROS node chỉ nối topic/service/parameter với API module; không
   nhét thuật toán hoặc protocol vào callback.
8. **Kiểm tra toàn hệ thống**: build/test Arduino và ROS 2 liên quan; kiểm tra
   xung đột pin, timer, UART, tên topic, protocol, watchdog và trạng thái boot.
   Không flash hoặc chạy cơ cấu nếu người dùng chưa yêu cầu rõ.
9. **Cập nhật ngữ cảnh**: cập nhật `SYSTEM_CONTEXT.md`, README liên quan và bảng
   trạng thái module. Ghi API nào đã được chốt, bằng chứng nào đã có và việc còn
   thiếu. Xóa code/test thay thế đã hết giá trị thay vì để bản sao chết.

Thiếu bất kỳ mục bắt buộc nào thì module giữ ở vùng test và trạng thái
`TESTED_NOT_MERGED`; không đưa vào production với TODO giả vờ hoàn thành.

## Tiêu chuẩn API module

Mỗi module production phải có:

- API public nhỏ, đặt tên theo chức năng chứ không theo phiên bản test.
- Kiểu và đơn vị rõ, ví dụ `dutyPermille`, `speedRpm`, `angleDeg`.
- `Config` riêng chứa pin, polarity, giới hạn và calibration; không rải magic
  number trong logic.
- `begin()` trả về hoặc lưu trạng thái khởi tạo có thể kiểm tra.
- Lệnh điều khiển có miền hợp lệ và hành vi rõ khi input ngoài miền.
- `stop()`/safe state cho actuator; boot mặc định không tự chạy.
- Dữ liệu quan sát/status đủ để ROS 2 hoặc safety module chẩn đoán lỗi.
- Không phụ thuộc trực tiếp module khác nếu một interface nhỏ có thể thay thế.

## Thứ tự tích hợp dự kiến

1. Bốn động cơ truyền động bánh xe: mỗi bánh một BLDC, có driver/Hall đã xác
   nhận, safe stop và API điều khiển từng motor hoặc cả nhóm.
2. Hai servo lái trước/sau: mỗi servo dùng JGB37-520 12 V/37 RPM qua một
   HW-039/IBT-2, có phản hồi vị trí, calibration center, giới hạn và API góc lái.
3. BNO055 UART: transport nhị phân, kiểm tra lỗi và API mẫu IMU.
4. Safety: watchdog, e-stop, fault aggregation và boot state.
5. Vehicle controller: ánh xạ vận tốc/góc quay thành lệnh motor và lái.
6. PC transport và ROS 2: protocol đã chốt, topic/service, parameter và telemetry.

Thứ tự có thể đổi theo yêu cầu người dùng, nhưng không được bỏ qua cổng merge.

## Ví dụ mốc tích hợp

Nếu hôm nay test xong bốn động cơ, chỉ tích hợp module `motors` với API dự kiến:

```text
begin(config) -> trạng thái khởi tạo
setDuty(motorId, dutyPermille) -> kết quả lệnh
setAllDuty(duty[4]) -> kết quả lệnh
stop(motorId)
stopAll()
getStatus(motorId) -> duty, chiều, Hall/fault đã xác nhận
```

Ngày mai test xong lái thì thêm module `steering`; không sửa nội bộ `motors` để
nhét logic lái. Khi vehicle controller được duyệt, controller chỉ gọi hai API
`motors` và `steering`, không truy cập chân Arduino trực tiếp.

## Trạng thái module

- `PROPOSED`: mới có thiết kế/pin đề xuất.
- `TESTING`: đang có firmware test, chưa đủ bằng chứng.
- `TESTED_NOT_MERGED`: test phần cứng đạt nhưng API production chưa duyệt.
- `MERGED`: có API, test, tài liệu và đã vào production.
- `BLOCKED`: thiếu thông tin/phần cứng làm thay đổi thiết kế; phải ghi rõ lý do.
