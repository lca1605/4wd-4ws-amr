# ARM Car — System Context

File này là điểm đọc đầu tiên để nắm nhanh phần cứng, pin map, trạng thái tích
hợp và các giả định chưa được xác nhận. Quy trình đưa code test vào production
nằm trong phần cuối file và được chuẩn hóa chi tiết tại `MERGE_RULES.md`.

## Quy ước trạng thái

| Trạng thái | Ý nghĩa |
|---|---|
| `CONFIRMED` | Người dùng đã xác nhận hoặc đã quan sát trực tiếp trên phần cứng/ảnh |
| `PROPOSED` | Pin/chức năng được đề xuất, chưa đấu dây và chưa triển khai đầy đủ trong firmware chính |
| `ASSUMED` | Suy luận kỹ thuật cần datasheet, ảnh rõ hơn hoặc phép đo để xác nhận |
| `UNKNOWN` | Chưa có đủ thông tin |
| `TEST_ONLY` | Chỉ thuộc firmware thử nghiệm, không đưa vào luồng xe chính |
| `TESTING` | Đang thử riêng, chưa đủ bằng chứng phần cứng |
| `TESTED_NOT_MERGED` | Test đạt nhưng API production chưa được duyệt/tích hợp |
| `MERGED` | Đã có API, test, tài liệu và nằm trong production |
| `BLOCKED` | Thiếu thông tin làm thay đổi thiết kế hoặc độ an toàn |

## Ảnh chụp trạng thái hiện tại

- `CONFIRMED` Bộ điều khiển cấp thấp: Arduino Mega 2560 R3, logic 5 V, 16 MHz.
- `CONFIRMED` PC giao tiếp Mega bằng USB CDC 115200 baud; cổng thường là
  `/dev/ttyACM0` nhưng phải dò lại sau mỗi lần cắm USB.
- `CONFIRMED` Hệ truyền động có bốn động cơ BLDC, mỗi động cơ kéo riêng một bánh
  xe. Bốn driver gồm ba board đỏ và một board vàng; vị trí cụ thể của từng loại
  driver ở bốn bánh vẫn chưa được chốt.
- `CONFIRMED` Hệ thống lái là hai servo lái riêng: một servo điều khiển cơ cấu
  lái cầu trước, một servo điều khiển cơ cấu lái cầu sau. Mỗi servo lái gồm một
  JGB37-520 12 V/37 RPM và một HW-039/IBT-2 dùng BTS7960.
- `CONFIRMED` IMU là BNO055 và yêu cầu giao tiếp UART.
- `CONFIRMED` Production đã được đưa về baseline sạch: firmware Mega không cấu
  hình I/O; ROS 2 chỉ có node/launch skeleton và chưa có protocol điều khiển.
- `TEST_ONLY` Mega hiện có thể đang chạy sketch `tests/arduino_mega_driver_test`, tự
  ramp D9 1 kHz từ 0 lên 50% khoảng 5 giây rồi giữ liên tục sau reset.
- `TESTING` `tests/arduino_mega_four_motor_test` đang ở cấu hình chẩn đoán D9-only:
  D9 nối `P` của một ZS-X11H và tự chạy 52% sau reset; D5/D6/D7/D8 LOW,
  BRAKE/STOP không nối.
- `CONFIRMED` D9 phát PWM và đồng hồ đo khoảng 3,7 V ở duty 80%. Trong phép thử
  từng chân ở duty 40%, D2–D5, D7 và D9–D13 hoạt động; D6 và D8 không hoạt động
  dưới cùng điều kiện thử nên được đánh dấu không sử dụng cho motor.
- `TEST_ONLY` `tests/arduino_mega_pwm_pin_test` dùng chọn từng D2–D13 ở duty 40%, boot
  tất cả LOW và tự STOP sau 10 giây để chọn chân thay thế D6 và D8.
- `TESTING` `tests/arduino_mega_front_steering_test` thử riêng servo lái cầu trước:
  RPWM D44, LPWM D45, R_EN D34, L_EN D35, encoder C1/C2 tại D20/D21. Firmware
  boot STOP, cho phép duty tới 100% và chạy theo thời gian hoặc số xung encoder;
  R_IS/L_IS chưa nối nên chưa đo dòng. STEP không có timeout khi encoder mất xung.
- `TESTING` `tests/arduino_mega_three_motor_test` thử đồng thời ba ZS-X11H đỏ bằng
  PWM 1 kHz tại D5/D2/D3 và đọc speed pulse `S/SC` tại A8/A11/A14. Firmware boot
  STOP, giới hạn 50% và watchdog 10 giây; mới build/test code, chưa có bằng chứng
  chạy phần cứng.
- `CONFIRMED` Người dùng quan sát motor nối D7 bị kích ngắn hai lần khi upload và
  mở terminal. M3 được chuyển tạm sang D3 để chẩn đoán; nguyên nhân reset vẫn cần
  pull-down 10 kOhm tại P-G vì chân Mega high-impedance trước `setup()`.
- `CONFIRMED` Các terminal test D9/bốn motor/một driver/PWM-pin mặc định compile
  và upload đúng firmware test trước khi mở serial, tránh dùng nhầm protocol.
  `SKIP_FIRMWARE_UPLOAD=1` chỉ dành cho trường hợp đã biết chắc sketch trên Mega.
- `PROPOSED` Pin map bên dưới chưa được triển khai trong production và không phải
  bằng chứng rằng dây đã được đấu đúng.

## Trạng thái tích hợp production

| Module | Trạng thái | Code production | Điều kiện tiếp theo |
|---|---|---|---|
| Bốn motor truyền động, mỗi bánh một motor | `TESTING` | Chưa có | Test đủ 3 driver đỏ + 1 vàng, Hall, safe stop; duyệt API |
| Hai servo lái cầu trước/sau | `PROPOSED` | Chưa có | Chốt pin, cảm biến vị trí, center, dòng và giới hạn |
| BNO055 UART | `PROPOSED` | Chưa có | Chốt breakout/đổi mức và test frame nhị phân |
| Safety | `PROPOSED` | Chưa có | Chốt watchdog, e-stop và fault policy |
| Vehicle controller | `PROPOSED` | Chưa có | Chỉ làm sau khi API motor/lái ổn định |
| PC transport | `PROPOSED` | Chưa có | Chốt protocol sau API cấp thấp |
| ROS 2 adapter | `PROPOSED` | Node rỗng | Chốt topic/service sau protocol |

## Sơ đồ hệ thống mục tiêu

```text
PC / ROS 2
    |
    | USB CDC 115200
    v
Arduino Mega 2560 R3
    |-- 3 x PWM/DIR/BRAKE/STOP --> 3 x driver BLDC đỏ --> 3 motor kéo 3 bánh
    |             `------------- Ha/Hb/Hc <-------------'
    |-- 1 x PWM/DIR/BRAKE ------> 1 x driver BLDC vàng --> motor kéo bánh thứ 4
    |-- RPWM/LPWM/EN -----------> HW-039/IBT-2 trước -----> servo lái cầu trước
    |                                                      (JGB37-520 12 V)
    |-- RPWM/LPWM/EN -----------> HW-039/IBT-2 sau -------> servo lái cầu sau
    |                                                      (JGB37-520 12 V)
    `-- UART1 + đổi mức logic --> BNO055
```

## Phân biệt truyền động và hệ thống lái

- **Bốn động cơ truyền động bánh xe**: bốn BLDC riêng, mỗi động cơ làm quay một
  bánh để xe chạy. Ba motor dùng driver đỏ ZS-X11H, motor còn lại dùng driver
  vàng; chưa gán chính xác driver nào vào bánh trước trái/phải hoặc sau trái/phải.
- **Hai servo lái**: không dùng để kéo bánh quay tiến/lùi. Servo trước quay cơ
  cấu đổi góc lái của cầu trước; servo sau quay cơ cấu đổi góc lái của cầu sau.
  Mỗi servo là một JGB37-520 kết hợp HW-039/IBT-2 và cần phản hồi vị trí để điều
  khiển góc/center chính xác.

## Arduino Mega 2560 R3

| Thuộc tính | Giá trị | Trạng thái |
|---|---:|---|
| MCU | ATmega2560 | `CONFIRMED` |
| Điện áp logic | 5 V | `CONFIRMED` |
| Xung clock | 16 MHz | `CONFIRMED` |
| Digital I/O | 54 | `CONFIRMED` |
| PWM output | 15, tại D2–D13 và D44–D46 | `CONFIRMED` |
| Analog input | 16, A0–A15 | `CONFIRMED` |
| Hardware UART | 4 | `CONFIRMED` |
| Flash / SRAM / EEPROM | 256 KB / 8 KB / 4 KB | `CONFIRMED` |
| USB–serial | ATmega16U2, CDC ACM | `CONFIRMED` |

Không cấp tải động lực từ chân Mega. Dòng 40 mA/chân là giới hạn tuyệt đối của
MCU, không phải dòng vận hành; thiết kế nên giữ thấp hơn và dùng driver/đệm phù
hợp. Mọi thiết bị giao tiếp trực tiếp phải nối chung GND tín hiệu.

Nguồn chính thức: [Arduino Mega 2560 Rev3](https://docs.arduino.cc/hardware/mega-2560),
[datasheet board](https://docs.arduino.cc/resources/datasheets/A000067-datasheet.pdf).

## Danh mục linh kiện

| ID | Linh kiện | Số lượng | Vai trò | Trạng thái |
|---|---|---:|---|---|
| DRIVE-RED | Driver BLDC đỏ ZS-X11H | 3 | Điều khiển 3 motor kéo của 3 bánh | `CONFIRMED` theo ảnh người dùng |
| DRIVE-YELLOW | Driver BLDC vàng, model chưa đọc chắc chắn | 1 | Điều khiển motor kéo của bánh còn lại | `CONFIRMED` số lượng; model `UNKNOWN` |
| STEER-ACTUATOR | Servo lái dùng JGB37-520, 12 V, 37 RPM | 2 | Một servo quay cơ cấu cầu trước, một servo quay cơ cấu cầu sau | `CONFIRMED`; encoder/phản hồi `UNKNOWN` |
| STEER-DRIVER | Module HW-039/IBT-2 dùng BTS7960 | 2 | Mỗi module điều khiển một servo lái JGB37-520 | `CONFIRMED`; pin silk/polarity cần đối chiếu thực tế |
| IMU-1 | Bosch BNO055 | 1 | Góc, quaternion, gia tốc, heading | `CONFIRMED`; loại breakout `UNKNOWN` |
| CTRL-1 | Arduino Mega 2560 R3 | 1 | I/O thời gian thực và an toàn | `CONFIRMED` |

Vị trí bánh cụ thể của ba driver đỏ và driver vàng chưa được chốt; chưa gán
`trước trái/trước phải/sau trái/sau phải` cho tới khi người dùng xác nhận.

## Driver BLDC đỏ ZS-X11H — 3 board

Thông tin đọc từ ảnh board đỏ do người dùng cung cấp trước đó:

- Nguồn động lực và ba pha: `VCC`, `GND`, `MA`, `MB`, `MC`.
- Hall: `GND`, `Hc`, `Hb`, `Ha`, `+5V`.
- Điều khiển tốc độ ngoài: chân `P` và `G`, PWM logic khoảng 2,5–5 V; ảnh ghi
  dải 50 Hz–20 kHz.
- Có ngõ analog `0–5V`, `DIR`, `BRAKE`, `STOP`; polarity của từng revision phải
  đo/xác nhận trước khi Mega điều khiển.
- `S/SC` là speed pulse output dự phòng cho tachometer; chân `5V` cạnh đó là
  nguồn ra cho tachometer, còn `P` là PWM input. Datasheet không công bố mức điện,
  kiểu output hoặc số xung/vòng của `S`, nên phải đo trước khi nối Mega.
- Jumper/cầu nối chọn biến trở trên board hoặc điều khiển ngoài.
- `ASSUMED` Hall output là logic 0–5 V/open-collector. Khi quay motor chậm, ba
  tín hiệu phải chuyển giữa các trạng thái hợp lệ; `000`/`111` cố định là lỗi.

Không cấp đồng thời 5 V từ Mega vào đường `+5V` Hall nếu driver đã cấp đường này.
Mega chỉ đọc song song `Ha/Hb/Hc` và dùng chung GND sau khi xác nhận mức điện áp.

Sơ đồ connector nhìn theo ảnh chú thích của board đỏ:

```text
Cọc động lực         Cọc điều khiển analog       Giắc Hall
MA                   5V                           GND
MB                   0-5V                         Hc
MC                   GND                          Hb
VCC                  DIR                          Ha
GND                  BRAKE                        +5V
                     STOP

Pad PWM riêng: P = signal PWM, G = signal ground
```

Thứ tự vật lý phải đối chiếu lại chữ silk trên từng board trước khi đấu; không
dựa riêng vào màu dây vì dây thay thế có thể khác ảnh.

## Driver BLDC vàng — 1 board

Thông tin đọc trực tiếp từ ảnh người dùng cung cấp tại
`/home/lecongcomputer/System/Downloads/datasheetDriver.jpeg`:

- Cọc trái: pha `U`, `V`, `W`, nguồn `VCC`, `GND`.
- Cọc phải: `5V`, input kép `0–5V/PWM`, `GND`, `DIR`, `BRAKE`, `GND`.
- Jumper chọn biến trở xanh trên board hoặc tín hiệu ngoài; chú thích ảnh yêu cầu
  tháo jumper khi dùng external signal.
- Pad chọn `0–5V` so với PWM tồn tại trên board; trạng thái hở/nối tắt phải đối
  chiếu trực tiếp chữ in trên đúng revision trước khi hàn.
- Ảnh không cho thấy giắc Hall. Vì vậy khả năng sensorless chỉ là `ASSUMED`, chưa
  được xem là thông số chắc chắn.
- Điện áp nguồn, dòng liên tục/đỉnh, tần số PWM và polarity `DIR/BRAKE` vẫn
  `UNKNOWN`; không lấy trị số quảng cáo của board đỏ áp sang board vàng.
- Pin map test PWM tạm thời: `P/0–5V PWM → Mega D9`, `G/Signal GND → Mega GND`.
  Không nối `5V`, `DIR` hoặc `BRAKE` trong bước test này. D9 được chọn vì đã có
  bằng chứng output hoạt động trong phép thử từng chân; đây là `TEST_ONLY`, chưa
  phải cấu hình production.
- `TESTING` `tests/arduino_mega_yellow_driver_test` đã có firmware/terminal riêng cho
  D9, boot LOW và không tự chạy; mới build/test code, chưa có bằng chứng motor vàng
  hoạt động.

Sơ đồ cọc nhìn từ trên xuống đúng theo ảnh board vàng:

```text
Cọc động lực         Cọc điều khiển
U                    5V output
V                    0-5V / PWM input
W                    Signal GND
VCC                  DIR
GND                  BRAKE
                     Signal GND
```

## Hai servo lái cầu trước/sau

`CONFIRMED` servo lái cầu trước và servo lái cầu sau là hai cụm độc lập. Mỗi cụm
dùng một động cơ giảm tốc DC JGB37-520 có nhãn 12 V, 37 RPM và một driver
HW-039/IBT-2. Hai cụm này chỉ quay cơ cấu đặt góc bánh lái; chúng không phải bốn
motor BLDC tạo lực kéo cho xe.

Tên “servo lái” mô tả chức năng toàn cụm. JGB37-520 bản thân là động cơ DC có
hộp số, không phải RC servo có sẵn bộ điều khiển vị trí. Con số 37 RPM được lưu
theo thông tin người dùng; dòng không tải, dòng định mức, dòng kẹt trục, mô-men
và loại encoder vẫn `UNKNOWN` cho tới khi có nhãn/datasheet đúng biến thể.

HW-039/IBT-2 thường dùng hai BTS7960 half-bridge thành một cầu H và đưa ra
`RPWM`, `LPWM`, `R_EN`, `L_EN`, `R_IS`, `L_IS`. Tên module đã `CONFIRMED`, nhưng
thứ tự pin và polarity vẫn phải đối chiếu chữ silk/ảnh đúng hai board thực tế.

Pinout HW-039/IBT-2 dự kiến cần đối chiếu trên ảnh thực tế:

```text
Logic: VCC, GND, RPWM, LPWM, R_EN, L_EN, R_IS, L_IS
Power: B+, B-, M+, M-
```

Thông số IC phù hợp để thiết kế biên an toàn:

| Thông số | Giá trị datasheet |
|---|---:|
| Dải điện áp vận hành VS | 5,5–27,5 V |
| Giới hạn tuyệt đối logic IN/INH | -0,3–5,3 V |
| Giới hạn dòng silicon | 40 A liên tục tại điều kiện nhiệt nêu trong datasheet; 60 A xung 10 ms |

Các trị số trên không phải dòng liên tục đảm bảo cho HW-039/IBT-2; terminal, PCB,
tản nhiệt, dây và dòng kẹt trục của JGB37-520 thường hạ giới hạn thực tế đáng kể.
Nguồn động lực 12 V cấp vào `B+`/`B-`, motor nối `M+`/`M-`; tuyệt đối không cấp
motor từ chân 5 V của Mega. Logic Mega và driver phải chung GND tín hiệu.

HW-039/IBT-2 chỉ điều khiển chiều và công suất. Muốn đặt góc lái/center chính xác
phải có phản hồi vị trí cơ cấu (potentiometer hoặc encoder phù hợp). Encoder gắn
trên một số biến thể JGB37-520 chỉ phản ánh vòng quay motor và vẫn cần quy đổi qua
hộp số/cơ cấu lái; hiện loại phản hồi thực tế là `UNKNOWN`.

Nguồn chính thức: [Infineon BTS7960 datasheet](https://www.infineon.com/assets/row/public/documents/10/57/infineon-bts7960-ds-en.pdf).

## IMU BNO055 UART

- UART cố định 115200 baud, 8 data bit, no parity, 1 stop bit.
- Chế độ UART của bare BNO055: `PS1=VDDIO`, `PS0=GND`; không để chân chọn
  protocol floating.
- Bare sensor: VDD 2,4–3,6 V; VDDIO 1,7–3,6 V. Không đưa TX 5 V của Mega trực
  tiếp vào RX của bare BNO055.
- `PROPOSED` dùng UART1: Mega `TX1 D18` qua level shifter tới BNO055 RX; BNO055
  TX qua level shifter tới Mega `RX1 D19`; nối chung GND.
- Một breakout có thể tích hợp regulator/level shifting, nhưng loại module hiện
  `UNKNOWN`, vì vậy mặc định thiết kế như thiết bị 3,3 V.
- Protocol UART là frame nhị phân truy cập register, không phải dòng ASCII.

Nguồn chính thức: [Bosch BNO055 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bno055-ds000.pdf),
[UART application note](https://www.bosch-sensortec.com/media/boschsensortec/downloads/application_notes_1/bst-bno055-an012.pdf).

## Pin map tích hợp đề xuất v0.3

Pin map này dùng các PWM đã kiểm chứng D5/D2/D3/D9, dành timer riêng cho hai
HW-039/IBT-2 và giữ UART1 cho IMU; các chân phản hồi được đánh dấu riêng theo
loại tín hiệu. Tất cả đều là `PROPOSED`, chưa phải pin map đã đấu hoặc đã được
firmware chính hỗ trợ.

### Bốn driver cho bốn motor truyền động bánh xe

| Driver | Loại | PWM | DIR | BRAKE | STOP | S/SC test | Hall A/B/C |
|---|---|---:|---:|---:|---:|---:|---|
| Motor 1 | Đỏ ZS-X11H | D5 | D22 | D26 | D30 | A8 | A8/A9/A10 |
| Motor 2 | Đỏ ZS-X11H | D2 | D23 | D27 | D31 | A11 | A11/A12/A13 |
| Motor 3 | Đỏ ZS-X11H | D3 | D24 | D28 | D32 | A14 | A14/A15/D10 |
| Motor 4 | Vàng | D9 (test PWM) | D25 | D29 | — | Chưa có | Không thấy trong ảnh |

Riêng firmware test hiện dùng PWM D5/D2/D3 và A8/A11/A14 để đọc `S/SC` của ba
driver đỏ. Vì mỗi chân S chiếm cùng chân dự kiến Hall A, phải chọn một trong hai
kiểu phản hồi khi thiết kế production; không nối đồng thời hai nguồn tín hiệu vào
một GPIO. D3 hiện là PWM M3; D9 dành cho test PWM driver vàng.

Driver vàng hiện chỉ có pin map PWM `TEST_ONLY` riêng ở D9; chưa có firmware
điều khiển nó trong `tests/arduino_mega_three_motor_test` và chưa có bằng chứng chạy.

`BRAKE` và `STOP` phải khởi tạo về mức không kích hoạt sau khi polarity thực tế
được đo. Trước đó để hở theo hướng dẫn board; không dựa vào tên pin để đoán mức.

### Hai HW-039/IBT-2 cho hai servo lái

| Chức năng | Cầu trước | Cầu sau | Trạng thái |
|---|---:|---:|---|
| RPWM | D44 | D11 | `PROPOSED` |
| LPWM | D45 | D12 | `PROPOSED` |
| R_EN | D34 | D36 | `PROPOSED` |
| L_EN | D35 | D37 | `PROPOSED` |
| R_IS | A0 | A4 | `PROPOSED`, cần xác nhận module có expose |
| L_IS | A1 | A5 | `PROPOSED`, cần xác nhận module có expose |
| Encoder C1/C2 | D20/D21 | Chưa chốt | `TESTING` cầu trước; chỉ vị trí tương đối |

### Giao tiếp và chân dự phòng

| Chức năng | Chân Mega | Trạng thái |
|---|---|---|
| USB CDC / ROS 2 | Serial0 qua ATmega16U2 | `CONFIRMED` |
| BNO055 RX/TX | TX1 D18 / RX1 D19 qua đổi mức | `PROPOSED` |
| Battery ADC | A6 qua cầu chia áp | `PROPOSED`, mạch chia áp `UNKNOWN` |
| Emergency-stop feedback | D38 | `PROPOSED` |
| Driver test cô lập | D9 | `TEST_ONLY`, không dùng trong firmware chính |

## Giao thức PC–Mega

Chưa có protocol production. Dạng `CMD,...`/`ODOM,...` trước đây đã được bỏ khỏi
main vì được tạo trước khi API bốn motor, lái và telemetry được xác nhận. Protocol
chỉ được thiết kế sau khi các API cấp thấp ổn định; ROS 2 không được tự định nghĩa
một schema khác với firmware Mega.

## Quy trình merge code test vào production

Quy trình đầy đủ nằm trong `MERGE_RULES.md`; đây là phần bắt buộc phải đọc cùng
ngữ cảnh phần cứng trước mỗi lần tích hợp:

1. Đọc đúng yêu cầu hiện tại và xác định phạm vi module được phép merge. Nếu chưa
   rõ input/output, đơn vị, pin, polarity, safe state hoặc API thì hỏi người dùng.
2. Đọc firmware test và bằng chứng phần cứng chỉ của module đó. Test build được
   chưa đủ; actuator phải có bằng chứng chạy, dừng và xử lý giới hạn liên quan.
3. Đề xuất API/config production trước khi chuyển code. Không copy nguyên sketch
   test, debug command hoặc auto-run behavior vào main.
4. Tách module theo trách nhiệm: config, driver I/O, logic thuần, safety và adapter.
   Entrypoint chỉ khởi tạo, nối dependency và gọi vòng đời.
5. Viết host test cho logic, compile test cho target và checklist phần cứng. Chỉ
   khi đạt mới chuyển trạng thái sang `MERGED`.
6. Build/test toàn bộ subsystem liên quan, kiểm tra xung đột pin/timer/UART rồi
   cập nhật file này, README và API. Xóa implementation cũ đã bị thay thế.

Ví dụ lộ trình: test xong cả bốn động cơ thì tạo duy nhất module `motors` với API
điều khiển từng motor/cả nhóm, `stop/stopAll` và status. Khi test lái hoàn tất,
thêm module `steering` riêng; không nhét logic lái vào `motors`. Vehicle controller
sau đó chỉ gọi hai API này. BNO055, safety, PC transport và ROS 2 tiếp tục là các
module riêng và chỉ được tích hợp khi đến đúng yêu cầu.

## Việc cần xác nhận trước khi sửa pin map trong code

- Driver đỏ/vàng nào nằm ở bánh nào.
- Model/revision và điện áp nguồn cho board vàng; board vàng có Hall hay không.
- Polarity và mức điện áp thực tế của `DIR`, `BRAKE`, `STOP` trên từng loại board.
- Jumper/pad cần đặt thế nào cho PWM ngoài trên đúng revision.
- Ảnh hai module HW-039/IBT-2 và thứ tự chân thực tế.
- Dòng không tải/định mức/kẹt trục của đúng JGB37-520; nguồn 12 V và fuse cho lái.
- Hai JGB37-520 có encoder hay không; nếu có, số xung và mức điện áp encoder.
- Cảm biến vị trí của cầu trước/sau và dải điện áp của nó.
- BNO055 là bare sensor hay breakout nào; breakout có chịu logic/power 5 V không.
- Điện áp pin, dòng cực đại, fuse, contactor/e-stop và cầu chia áp battery ADC.
- Bán kính bánh, tỉ số truyền và số chuyển trạng thái Hall mỗi vòng bánh.

## Quy tắc an toàn

- Không flash/reset firmware test khi bánh chạm đất: sketch test hiện tự chạy D9.
- Firmware chính luôn boot ở duty 0, disable cầu H và chờ lệnh hợp lệ.
- Không dùng chân Mega để cấp tải motor, cơ cấu lái hoặc Hall nếu driver đã có nguồn.
- Không nối nguồn 5 V của hai thiết bị với nhau nếu cả hai đều là nguồn output.
- Không đổi chiều khi motor/cơ cấu lái còn chuyển động.
- Không dùng giới hạn dòng danh nghĩa của IC thay cho fuse và giới hạn nhiệt thực tế.
