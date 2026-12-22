# IoT-1: hướng dẫn chạy từ đầu đến cuối

Bản 22/12/2026, viết cho người chạy test trên một máy tính mới, chưa có gì. Mỗi bước có mục **Tải code** lấy đúng phần code của bước đó từ GitHub. Các bản hướng dẫn cũ hơn (kể cả `docs\HUONG_DAN_CODE.md` trong code cũ) không dùng nữa.

Kho code: https://github.com/nguyencongthanh668-web/iot1-esp32-power-profile

Làm lần lượt từ bước 0 đến bước 12. Mỗi bước chỉ sang bước sau khi đã đạt, vì bước sau dùng kết quả của bước trước.

**Tình trạng hiện tại:** mọi firmware đã biên dịch được bằng ESP-IDF v5.3.2, script PC đã chạy trên dữ liệu giả lập. Chưa firmware nào được nạp lên kit. Các con số "phải thấy" ở phần có mạch là tính từ code và datasheet, không phải số đã đo. Số nhóm đo được mới là số ghi vào báo cáo.

## Mục lục

1. [Nhận việc: thư mục, linh kiện, ba kit](#1-nhận-việc-thư-mục-linh-kiện-ba-kit)
2. [Thứ tự code](#2-thứ-tự-code)
3. [Thông số nào ghi vào đâu](#3-thông-số-nào-ghi-vào-đâu)
4. [Lệnh dùng chung](#4-lệnh-dùng-chung)
5. [Các bước 0 đến 12](#bước-0-cài-máy-và-chạy-phần-chỉ-cần-pc)
6. [File CSV: đọc, kiểm tra, dùng thế nào](#6-file-csv-đọc-kiểm-tra-dùng-thế-nào)
7. [Lưu log và bằng chứng](#7-lưu-log-và-bằng-chứng)
8. [Kết quả đưa vào phần nào của nhật ký](#8-kết-quả-đưa-vào-phần-nào-của-nhật-ký)
9. [Lỗi hay gặp](#9-lỗi-hay-gặp)

---

## 1. Nhận việc: thư mục, linh kiện, ba kit

**Cần nhận từ nhóm:** ba kit ESP32 kèm hai anten, module INA226, module AMS1117, tụ, bộ điện trở, tải 33 Ω, AO3400A đã hàn lên đế, hai breadboard, dây cắm, ba cáp USB-C **có dây dữ liệu**, cáp USB sang DC, củ sạc 5 V, đồng hồ vạn năng đo được µA, và ảnh sơ đồ nguyên lý bản 18/12.

**Phải trả lại cho nhóm:** xem mục 7.

Toàn bộ code để ở `C:\iot1`. Giữ đường dẫn ngắn, không dấu cách, không dấu tiếng Việt, vì ESP-IDF build lỗi khi đường dẫn có dấu cách hoặc quá dài.

```
C:\iot1\
  docs\        hướng dẫn này và sổ So_ket_qua_IoT-1.xlsx
  firmware\    code nạp vào kit (tải dần theo từng bước)
  pc_tools\    code chạy trên máy tính
  ket_qua\     bạn tự tạo, để ảnh và log
```

**Ba kit.** Dán nhãn trước khi làm gì khác. Ba kit giống hệt nhau nên rất dễ nạp nhầm.

| Nhãn | Vai trò | Cắm USB lúc đo? |
|---|---|---|
| **U1** Logger | Đọc INA226, ghi dòng điện và các cạnh tín hiệu | Có |
| **U3** DUT | Node Wi-Fi được đo | **Không** |
| **U4** Gateway | Phát Wi-Fi, trả ACK, nhận log của DUT | Có |

Dây nối (S0, S1, GW_RX đi qua điện trở 1 kΩ, tất cả chung GND):

| Tín hiệu | Từ | Đến |
|---|---|---|
| SDA, SCL | U1 GPIO21, GPIO22 | INA226 SDA, SCL |
| ALERT | INA226 ALE | U1 GPIO27 |
| S0 (đang gửi tin) | U3 GPIO25 | U1 GPIO32 |
| S1 (đang kết nối) | U3 GPIO26 | U1 GPIO33 |
| GW_RX | U4 GPIO25 | U1 GPIO19 |
| PULSE | U1 GPIO4 | R4 (100 Ω) vào cổng AO3400A |

**Hai jumper cần nhớ**

| Tình huống | JP1 (IN− → 3V3 của DUT) | JP2 (EN → GND) |
|---|---|---|
| Nạp code cho DUT bằng USB | **Rút** | Rút |
| Đo với tải điện trở hoặc tải xung | **Rút** | – |
| Đo dòng nền | Cắm | Cắm (hoặc thay bằng đồng hồ µA) |
| Đo DUT chạy bình thường | Cắm | Rút |

> **Cảnh báo:** không bao giờ để DUT vừa cắm USB vừa cắm JP1. Hai nguồn 3,3 V sẽ đẩy dòng vào nhau.

---

## 2. Thứ tự code

| Bước | Code nạp / chạy | Vào đâu | Để làm gì | Cần thêm |
|---|---|---|---|---|
| 0 | `pc_tools\v0.1`, `v1.0\tests`, `gia_lap.py` | PC | Kiểm tra công thức trước khi có số thật | – |
| 1 | Không có code | – | Đo nguồn AMS1117 bằng đồng hồ | AMS1117, C1, INA226, 33 Ω |
| 2 | `firmware\logger\v0.1_i2c_id` | U1 | INA226 có trả lời không, nút BOOT | U1, INA226 |
| 3 | `firmware\logger\test_phan_cung` | U1 | Tần số mẫu, nhiễu, timer, thanh ghi | Dây ALERT, 33 Ω |
| 4 | `firmware\logger\v0.2_polling` + `pc_tools\v0.2` | U1, PC | Hiệu chuẩn, ra k và I0 | Đồng hồ, 3 điện trở |
| 5 | `firmware\logger\v0.3_alert_isr` | U1 | Chạy liền 30 phút không mất mẫu | 330 Ω |
| 6 | `firmware\gateway\v0.1_softap_ack` | U4 | Phát Wi-Fi và trả ACK | U4, laptop |
| 7 | `firmware\logger\v1.0` + `firmware\gateway\v1.0` | U1, U4 | Bản đo thật; kiểm chứng tải xung ≤ 5 % | AO3400A, 33 Ω |
| 8 | `firmware\dut\v0.1_marker_test` | U3 | Dây S0, S1; dòng nền | U3 |
| 9 | `firmware\dut\v0.2_wifi_udp` | U3 | DUT nối được Gateway | – |
| 10 | `firmware\dut\v1.0` (c2prof, rồi C0) | U3 | C2 có ngủ thật không, chạy thử cả hệ | – |
| 11 | `firmware\dut\v1.0` (C0, C1, C2) | U3 | 9 lượt đo chính, mỗi lượt 30 phút | – |
| 12 | `pc_tools\v1.0\tong_hop.py` | PC | Bảng so sánh C0, C1, C2 | – |

**Code của từng bước nằm ở đâu trên GitHub**

| Bước | Lấy từ | Tên dùng trong lệnh |
|---|---|---|
| 2 | Nhánh Tuần 13 | `origin/feature/tuan13-khoi-tao` |
| 0 (phần kiểm tra), 3 | Nhánh Tuần 16 | `origin/feature/tuan16-bai-test` |
| 0 (phần còn lại), 4 đến 12 | Pull Request số 1 (đã đóng, code vẫn còn) | `code-day-du`, tạo ở bước 0 |

Nhánh `main` chỉ có tài liệu, không có code chạy được. Bấm "Download ZIP" ở trang chủ kho sẽ được thư mục gần như trống.

Vì sao có nhiều phiên bản: v0.x mỗi bản chỉ kiểm tra một việc, hỏng thì biết ngay hỏng ở đâu. Từ bước 7 trở đi U1 và U4 giữ nguyên v1.0, chỉ thay code của U3.

---

## 3. Thông số nào ghi vào đâu

| Thông số | Có ở bước | Script tự lưu vào | Bạn ghi vào sổ Excel, sheet |
|---|---|---|---|
| Cổng COM của U1, U3, U4 | 2 | – | Thong so chung |
| V0 không tải, V0 có tải | 1 | – | Thong so chung |
| Chu kỳ mẫu thật, nhiễu, mẫu mất | 3 | – | Thong so chung, Bai test |
| Dòng đọc trên đồng hồ ở 4 mức tải | 4 | – | Hieu chuan |
| k, I0 | 4 | `calib.json` (`cal_k`, `cal_i0_a`) | Thong so chung |
| V_tai, R thật của tải 33 Ω | 7 | `meta.json` của lượt đó | Thong so chung |
| I_EN, dòng nền | 8 và mỗi lượt ở 11 | `calib.json` (`i_en_a`, `i_nen_en_gnd_a`) | Thong so chung, Luot do |
| V0 của từng lượt | 11 | `meta.json` (`v0_v`), do bạn gõ sau `--v0` | Luot do |
| Kết quả từng lượt | 11 | `summary.json` | Luot do |
| Kết quả gộp | 12 | `ket_qua.csv` | – |

Đường đi của số liệu:

```
đồng hồ ──► hieu_chuan.py ──► calib.json ──► thu_log.py ──► meta.json ─┐
INA226  ──► Logger (U1) ────────────────► logger.csv ───────────────────┼─► phan_tich_nang_luong.py ─► summary.json ─► tong_hop.py ─► ket_qua.csv
DUT     ──► Gateway (U4) ───────────────► gateway.csv ──────────────────┘
```

`thu_log.py` chép nội dung `calib.json` vào `meta.json` **lúc đo**. Sửa `calib.json` sau đó không làm thay đổi lượt đã đo; muốn tính lại phải sửa `meta.json` của lượt ấy rồi chạy lại phân tích.

---

## 4. Lệnh dùng chung

Có hai loại cửa sổ, mở cả hai:

- **ESP-IDF 5.3 PowerShell** để gõ `idf.py` (build và nạp).
- **PowerShell thường** để chạy script Python.

Lệnh `git` gõ ở cửa sổ nào cũng được. Đặt đường dẫn và cổng COM ở đầu mỗi cửa sổ, thay số cổng theo máy bạn. Đóng cửa sổ mở lại thì phải đặt lại:

```powershell
$IOT = "C:\iot1"
$U1 = "COM5"; $U3 = "COM7"; $U4 = "COM6"
```

Tìm số cổng: mở Device Manager, mục Ports (COM & LPT), cắm từng kit và xem cổng nào hiện thêm (tên có chữ CP210x).

Nạp một firmware:

```powershell
cd $IOT\firmware\logger\v0.1_i2c_id
idf.py set-target esp32          # chỉ cần lần đầu với mỗi thư mục
idf.py -p $U1 flash monitor      # build, nạp, mở màn hình log
```

Thoát monitor bằng `Ctrl+]`. **Một cổng COM chỉ một chương trình dùng được**, nên phải thoát monitor trước khi chạy script Python.

Nếu nạp mà đứng ở `Connecting....`: giữ nút BOOT trên kit, thả ra khi thấy `Writing`.

---

## Bước 0: cài máy và chạy phần chỉ cần PC

**Cài bốn thứ, theo thứ tự:**

| Phần mềm | Lấy ở | Lưu ý khi cài | Kiểm tra bằng |
|---|---|---|---|
| Git | https://git-scm.com | Để mặc định, Next hết | `git --version` |
| Python 3.10 trở lên | https://www.python.org | Tick **Add python.exe to PATH** | `python --version` |
| ESP-IDF v5.3.2 | https://dl.espressif.com/dl/esp-idf/ | Chọn bản 5.3.x, chip ESP32, để mặc định thư mục `C:\Espressif`. Tải khá lâu | Mở *ESP-IDF 5.3 PowerShell*, gõ `idf.py --version` |
| Driver CP210x | Trang Silicon Labs, tìm "CP210x VCP drivers" | Cắm kit vào thấy cổng COM sẵn thì khỏi cài | Device Manager → Ports |

**Tải code, lần đầu tiên.** Bốn lệnh này chỉ chạy một lần trên mỗi máy:

```powershell
git clone https://github.com/nguyencongthanh668-web/iot1-esp32-power-profile C:\iot1
cd C:\iot1
git fetch origin pull/1/head:code-day-du
git switch -c may-test
```

Kiểm tra: `git branch -a` phải có `code-day-du`, `may-test`, `remotes/origin/feature/tuan13-khoi-tao` và `remotes/origin/feature/tuan16-bai-test`.

`may-test` là nhánh riêng trên máy bạn để lấy code về. **Không `git push`**: kết quả trả qua Drive (mục 7), code do nhóm tự đẩy.

**Tải code cho bước 0** (script PC, hướng dẫn, sổ kết quả):

```powershell
cd C:\iot1
git checkout code-day-du -- pc_tools
git checkout origin/feature/tuan16-bai-test -- pc_tools/v1.0/bai_test_pc.py docs
cd pc_tools
pip install -r requirements.txt
```

Mỗi bước sau chỉ thêm một lệnh dạng `git checkout <nguồn> -- <thư mục>`. Lệnh này chép đúng thư mục đó về máy, các thư mục khác giữ nguyên. Gõ dấu `/` trong lệnh git, không gõ `\`.

**Khi nhóm báo đã sửa code:** chạy `git fetch origin`, rồi gõ lại lệnh Tải code của bước đó. Lệnh này ghi đè thư mục, nên nếu bạn có sửa gì (ví dụ `INA_CFG` ở bước 5) thì ghi lại trước.

**Không dùng được Git** thì tải ba file ZIP bằng trình duyệt rồi chép chồng vào `C:\iot1`, theo đúng thứ tự này:

| Thứ tự | ZIP | Chép phần nào |
|---|---|---|
| 1 | https://github.com/nguyencongthanh668-web/iot1-esp32-power-profile/archive/b2331ef.zip | `firmware` và `pc_tools` |
| 2 | https://github.com/nguyencongthanh668-web/iot1-esp32-power-profile/archive/refs/heads/feature/tuan13-khoi-tao.zip | Chỉ `firmware\logger\v0.1_i2c_id` (ghi đè) |
| 3 | https://github.com/nguyencongthanh668-web/iot1-esp32-power-profile/archive/refs/heads/feature/tuan16-bai-test.zip | `firmware\logger\test_phan_cung`, `pc_tools\v1.0\bai_test_pc.py`, `docs` |

Làm cách này thì bỏ qua mọi mục Tải code ở các bước sau.

**0a. Công thức tích phân**

```powershell
cd $IOT\pc_tools\v0.1
python gia_lap_don_gian.py sim.csv --giay 1800
python phan_tich_v01.py sim.csv --v0 3.3
```

Phải thấy: E = 122,3640 J (đáp án 122,3739 J), khoảng mẫu lớn nhất 1,120 ms, mẫu thiếu 0, `DAT`.

**0b. Kiểm thử tự động và một lượt đo giả**

```powershell
cd $IOT\pc_tools\v1.0
python -m unittest discover -s tests -v
python gia_lap.py data/gia_lap --phut 2
python bai_test_pc.py tan-so data/gia_lap/logger.csv
python phan_tich_nang_luong.py data/gia_lap
```

Phải thấy: `Ran 6 tests ... OK`; `f_thuc_Hz 909.091` với ba dòng `DAT`; `I_tb_mA` khoảng 3,008; `"ok": true`.

| Nếu sai | Làm gì |
|---|---|
| `git` không nhận | Cài xong Git phải đóng PowerShell mở lại |
| `Repository not found` khi clone | Kho đang để riêng tư hoặc gõ sai địa chỉ. Nhờ chủ kho thêm bạn làm collaborator |
| `invalid reference: origin/feature/tuan16-bai-test` | Chạy `git fetch origin`. Vẫn lỗi thì nhánh chưa được đẩy lên, báo nhóm |
| `pathspec ... did not match` | Gõ sai tên thư mục, hoặc dùng `\` thay vì `/` |
| `python` không nhận | Cài lại Python, tick "Add to PATH" |
| `No module named numpy` | Chạy lại lệnh `pip install` ở trên |
| `No module named iot1lib` | Đang đứng sai thư mục, phải `cd` vào `pc_tools\v1.0` |

**Ghi lại:** các bài I1 đến I7 trong sheet *Bai test* đã điền sẵn. Đo xong bước này thì xóa thư mục `data\gia_lap` để không lẫn với số thật.

---

## Bước 1: nguồn 3,3 V (chỉ dùng đồng hồ)

**Tải code:** không cần.

Lắp USB 5 V → AMS1117 → C1 470 µF → IN+ của INA226. **Rút JP1.** Chú ý cực của C1.

1. Bật nguồn, đo điện áp hai đầu C1. Đây là V0 không tải.
2. Cắm 33 Ω từ SHUNT_OUT (IN−) xuống GND. Đo lại tại IN+ và IN−.
3. Để 5 phút, đo lại IN+.

| Phải thấy | Nếu sai |
|---|---|
| V0 không tải 3,20 đến 3,40 V | 5 V: cắm nhầm chân ra. 0 V: đảo chân, hoặc cáp USB không ra điện. Tắt nguồn rồi mới kiểm tra |
| IN− có tải không dưới 3,0 V | Dây dài hoặc breadboard lỏng. Dùng dây ngắn, cắm lỗ khác |
| Sau 5 phút lệch dưới 1 % | Đo lại điện áp 5 V đầu vào, đổi củ sạc |

**Ghi vào:** *Thong so chung* (hai giá trị V0), *Bai test* A1, A2, A3.

---

## Bước 2: Logger v0.1.1, INA226 có trả lời không

**Tải code:**

```powershell
cd C:\iot1
git checkout origin/feature/tuan13-khoi-tao -- firmware/logger/v0.1_i2c_id
```

Xong phải có file `firmware\logger\v0.1_i2c_id\main\main.c`, dòng thứ hai ghi *Logger v0.1.1*. Nếu ghi v0.1 là đã lấy nhầm bản cũ không có nút BOOT.

**Nối:** INA226 VCC → 3V3 của U1, GND, SDA → GPIO21, SCL → GPIO22.

```powershell
cd $IOT\firmware\logger\v0.1_i2c_id
idf.py set-target esp32
idf.py -p $U1 flash monitor
```

Phải thấy:

```
Quet I2C...
  thay thiet bi o 0x40
INA226: manufacturer = 0x5449 (mong doi 0x5449), die = 0x2260 (mong doi 0x2260) -> DAT
Nhan nut BOOT de bat/tat ghi mau.
```

Nhấn **BOOT** một lần: hiện `#BTN lan 1: BAT ghi mau`, sau đó mỗi giây một dòng `S,số thứ tự,thời gian µs,raw,dòng mA`. Cắm 33 Ω thì dòng phải nhảy lên khoảng 100 mA, raw khoảng 4000.

| Nếu sai | Làm gì |
|---|---|
| Không thấy 0x40 | Đổi chéo SDA và SCL, đo 3V3 trên VCC của INA226 |
| Thấy địa chỉ khác, ví dụ 0x41 | Chân A0/A1 không nối GND |
| `KHONG DAT` dù có 0x40 | Không phải INA226 (có thể INA219), chụp ảnh chữ trên chip |
| Dòng âm | IN+ và IN− bị đảo, đổi hai dây |
| Có tải mà dòng vẫn 0 | Tải không nối vào IN−, hoặc nguồn 3,3 V chưa bật |
| raw đứng ở 32767 | Quá thang, có chỗ chập. Tắt nguồn ngay |

**Ghi vào:** cổng COM ở *Thong so chung*; B1 ở *Bai test*. Chụp màn hình có dòng `DAT`.

---

## Bước 3: firmware test phần cứng

Đây là bước trả lời các góp ý của thầy về timer, nhiễu, thanh ghi và tần số lấy mẫu.

**Tải code:**

```powershell
cd C:\iot1
git checkout origin/feature/tuan16-bai-test -- firmware/logger/test_phan_cung
```

Xong phải có file `firmware\logger\test_phan_cung\main\main.c`.

**Nối thêm:** INA226 ALE → GPIO27.

```powershell
cd $IOT\firmware\logger\test_phan_cung
idf.py set-target esp32
idf.py -p $U1 flash monitor
```

Hiện dòng `#MENU` thì gõ phím số. Mỗi bài kết thúc bằng `#XONG`.

| Phím | Chuẩn bị | Phải thấy | Bài test |
|---|---|---|---|
| **1** | – | 4 dòng `DAT` | B1 đến B4 |
| **2** | Tải nào cũng được | `T_trungvi_us` trong 990 đến 1210, `mau_mat` = 0, `loi_I2C` = 0 | C1, C4. Hở tải thì lấy luôn D8 |
| **3** | Giữ 33 Ω, không chạm vào mạch | 8 dòng. Mức chậm mất 0 mẫu; dự đoán 204 và 140 µs mất nhiều | E1 |
| **4** | Giữ 33 Ω | 5 dòng, so cột `nhieu_sigma_mA` | E2 |
| **5** | – | Trễ nhỏ mất 0; trễ 1200 và 2500 µs mất mẫu mà `canh_ALERT` vẫn khoảng 1005 | C5 |
| **6** | – | 400 kHz: 0 lỗi, 0 sai giá trị | B5 |
| **7** | Nhấn BOOT đúng 20 lần trong 20 s | Mức nhỏ nhất có sai số 0 | E3 |
| **8** | – | `vTaskDelay` trôi nhiều nhất, `vTaskDelayUntil` và `esp_timer` gần như không trôi | E6 |
| **9** | **Rút dây GW_RX khỏi GPIO19**, nối GPIO18 → GPIO19 | Xung rộng đủ 1000/1000; tìm mức nhỏ nhất còn `DAT` | E5 |
| **0** | – | Bit lên 1 rồi về 0; REG_WRITE tốn ít chu kỳ hơn | F2, F3 |

Phím 2, 3, 7 chạy lại 3 đến 5 lần, ghi trung bình.

| Nếu sai | Làm gì |
|---|---|
| Phím 2 báo `khong co canh ALERT` | Dây ALE → GPIO27 lỏng hoặc cắm sai chân |
| `T_trungvi_us` khoảng 2200 | Đọc không kịp, mất một nửa số mẫu. Kiểm tra dây I²C, chạy phím 6 |
| `T_trungvi_us` khoảng 1250 trở lên | Ngoài datasheet. Chạy lại 3 lần, nếu vẫn vậy thì ghi "không đạt" và đổi module |
| Phím 6 có lỗi ở 400 kHz, 100 kHz thì không | Dây I²C quá dài. Rút ngắn dưới 15 cm |
| `nhieu_sigma_mA` lớn bất thường ngay cả ở mức 8,244 ms | Tải lỏng hoặc nguồn nhiễu, kiểm tra C1 |
| Phím 9 mọi mức đều 0 | Quên nối GPIO18 → GPIO19 |

**Lưu log:** bôi đen phần kết quả trong monitor, dán vào `ket_qua\buoc03\phim2_lan1.txt`. Các dòng có dấu phẩy là CSV, dán được vào Excel (Data → Text to Columns → Comma).

**Ghi vào:** *Bai test* các mã ở cột cuối; chu kỳ mẫu thật vào *Thong so chung*.

Xong bước này nhớ **nối lại dây GW_RX**, bỏ dây GPIO18.

---

## Bước 4: hiệu chuẩn, ra k và I0

INA226 và shunt có sai lệch nhỏ. Bước này so với đồng hồ để tìm k và I0, sau đó mọi phép tính dùng: `I thật = (I đo − I0) / k`.

**Tải code:**

```powershell
cd C:\iot1
git checkout code-day-du -- firmware/logger/v0.2_polling
```

Xong phải có file `firmware\logger\v0.2_polling\main\main.c`.

```powershell
cd $IOT\firmware\logger\v0.2_polling
idf.py set-target esp32
idf.py -p $U1 flash
```

**Nối (JP1 rút):** SHUNT_OUT → que đỏ đồng hồ → que đen → điện trở → GND. Thang 2 mA cho 3,3 kΩ, thang 200 mA cho 330 Ω và 33 Ω. Không dùng thang 10 A.

Với từng mức, chạy lệnh và đọc đồng hồ trong lúc nó ghi 60 s:

```powershell
cd $IOT\pc_tools\v0.2
python doc_serial.py $U1 hotai.csv --baud 115200 --giay 60
python doc_serial.py $U1 r3k3.csv  --baud 115200 --giay 60
python doc_serial.py $U1 r330.csv  --baud 115200 --giay 60
python doc_serial.py $U1 r33.csv   --baud 115200 --giay 60
```

Mỗi 10 s phải hiện một dòng `#STAT,số mẫu,khoảng lớn nhất µs,dòng mA`, số mẫu khoảng 2270.

| Tải | Dòng phải gần | raw gần |
|---|---|---|
| Hở | 0 (trong ±0,1 mA) | 0 (trong ±4) |
| 3,3 kΩ | 1,0 mA | 40 |
| 330 Ω | 10 mA | 400 |
| 33 Ω | 100 mA | 4000 |

Tính hệ số. Số sau dấu `:` là số **đọc trên đồng hồ** (mA), dùng dấu chấm. Các số dưới đây là ví dụ:

```powershell
python hieu_chuan.py hotai.csv:0 r3k3.csv:0.98 r330.csv:9.95 r33.csv:99.1
copy calib.json ..\v1.0\calib.json
```

Đừng quên lệnh `copy`. Từ bước 7 script chạy ở `v1.0` và chỉ thấy `calib.json` nằm ở đó.

Phải thấy: k trong khoảng 0,95 đến 1,05, |I0| dưới 0,1 mA, và file `calib.json`. Với mỗi tải, sai lệch sau hiệu chuẩn không quá 1,5 %.

| Nếu sai | Làm gì |
|---|---|
| k khoảng 0,1 hoặc 10 | Gõ nhầm đơn vị, phải là mA |
| k lệch quá 5 % | Shunt trên module không phải R100, hoặc đồng hồ yếu pin |
| Chỉ mức 3,3 kΩ lệch nhiều | Đồng hồ thang nhỏ có nội trở lớn. Bình thường, miễn là đọc đồng hồ đúng lúc nó đang mắc nối tiếp |
| File trống hoặc toàn ký tự lạ | Sai baud. v0.2 dùng 115200 |

**Ghi vào:** *Hieu chuan* (cột đồng hồ và cột INA226), k và I0 vào *Thong so chung*; D1 đến D4. Tháo ra lắp lại mức 33 Ω ba lần cho D5.

---

## Bước 5: Logger v0.3, chạy liền 30 phút

**Tải code:**

```powershell
cd C:\iot1
git checkout code-day-du -- firmware/logger/v0.3_alert_isr
```

Xong phải có file `firmware\logger\v0.3_alert_isr\main\main.c`.

**Nối:** ALE → GPIO27, tải 330 Ω cố định (không qua đồng hồ).

```powershell
cd $IOT\firmware\logger\v0.3_alert_isr
idf.py set-target esp32
idf.py -p $U1 flash
cd $IOT\pc_tools\v0.2
python doc_serial.py $U1 g2_30phut.csv --baud 921600 --giay 1800
python phan_tich_v02.py g2_30phut.csv --calib calib.json --v0 3.30
cd ..\v1.0
python bai_test_pc.py tan-so ..\v0.2\g2_30phut.csv
```

Trong 30 phút đừng để máy tính ngủ.

| Phải thấy | Nếu sai |
|---|---|
| `#STAT` mỗi 10 s: khoảng 9090 mẫu, khoảng lớn nhất dưới 1650, cột cuối = 0 | Cột cuối tăng: UART hoặc CPU không kịp, xem dưới |
| Khoảng 1,64 triệu mẫu, file khoảng 40 đến 45 MB | Ít hơn nhiều: máy tính đã ngủ hoặc cáp lỏng |
| `tan-so` in ba dòng `DAT` | `khong_mat_mau` không đạt: xem `mat_theo_dt` |
| Dòng từng 60 s gần bằng nhau | Trôi dần: tải nóng hoặc nguồn trôi, xem lại bước 1 |

Nếu mất mẫu: đóng các chương trình nặng, đổi cổng USB, chạy lại. Vẫn mất thì đổi `INA_CFG` từ `0x4125` sang `0x4325` (4,4 ms một mẫu, vẫn dưới 10 ms) và ghi lý do vào nhật ký. Khi đó ở bước 7 trở đi thêm `--cfg 4` vào mọi lệnh `thu_log.py`.

**Ghi vào:** C3 (so thời lượng trong file với đồng hồ máy tính), số mẫu, khoảng lớn nhất, mẫu mất.

---

## Bước 6: Gateway v0.1

**Tải code:**

```powershell
cd C:\iot1
git checkout code-day-du -- firmware/components firmware/gateway/v0.1_softap_ack
```

Xong phải có thư mục `firmware\components\iot1_protocol` (định dạng gói tin dùng chung, thiếu nó thì Gateway và DUT không build được).

```powershell
cd $IOT\firmware\gateway\v0.1_softap_ack
idf.py set-target esp32
idf.py -p $U4 flash monitor
```

Phải thấy `#GW v0.1: SoftAP IOT1_GW kenh 6, cho goi UDP cong 5005`. Nối Wi-Fi laptop vào `IOT1_GW`, mật khẩu `iot1nhom5`, rồi ở cửa sổ kia:

```powershell
cd $IOT\pc_tools\v1.0
python bai_test_pc.py goi-loi
```

Phải thấy 5 dòng `DAT`: gói đúng và gói trùng có ACK, gói sai không có ACK.

| Nếu sai | Làm gì |
|---|---|
| Không thấy Wi-Fi IOT1_GW | Gắn anten vào đầu IPEX của U4 |
| Mọi dòng "không có ACK" | Laptop tự nhảy về Wi-Fi khác, hoặc tường lửa Windows chặn Python |

**Ghi vào:** G3. Đếm `rx_dup` chỉ có ở Gateway v1.0 nên sau bước 7 chạy lại lệnh này một lần.

---

## Bước 7: Logger v1.0, Gateway v1.0 và tải xung

**Tải code:**

```powershell
cd C:\iot1
git checkout code-day-du -- firmware/components firmware/gateway/v1.0 firmware/logger/v1.0
```

Xong phải có `firmware\gateway\v1.0` và `firmware\logger\v1.0`.

```powershell
cd $IOT\firmware\gateway\v1.0
idf.py set-target esp32
idf.py -p $U4 flash
cd $IOT\firmware\logger\v1.0
idf.py set-target esp32
idf.py -p $U1 flash
```

**7a. Tải xung.** JP1 rút, tháo U3. Lắp R4 100 Ω, R5 100 kΩ, Q1 AO3400A, R6 33 Ω như sơ đồ.

Trước hết đo hai số cho lệnh bên dưới:

- **R-tai:** đo điện trở R6 bằng đồng hồ khi chưa có nguồn.
- **V-tai:** rút dây PULSE khỏi GPIO4, cắm tạm vào 3V3 của U1 để MOSFET dẫn liên tục, đo điện áp hai đầu R6. Cùng lúc đo điện áp tại IN+, đó là số cho `--v0`. Xong cắm PULSE lại GPIO4.

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --chi-logger --phut 5 --tai-xung 10 --v0 3.28 --v-tai 3.26 --r-tai 33.1 --calib calib.json
python phan_tich_nang_luong.py data/<tên thư mục vừa tạo> --tai-xung
```

Ba số 3.28, 3.26, 33.1 là ví dụ, thay bằng số bạn đo. Làm lại với `--tai-xung 1`.

`thu_log.py` phải in `#PONG,logger_v1.0`, `#OK,cfg=0x4125`, `#OK,pulse_pct=10`, `#HDR,...` rồi `Da luu data\...`. Kết quả phải có `"dat_5pct": true` ở cả hai mức.

Ở mức 1 % có sẵn một lệch nhỏ khoảng −1 %: bộ LEDC làm tròn 1 % thành 81/8192 = 0,989 %. Đây là đặc điểm của code, ghi vào báo cáo như một nguồn sai số.

**7b. Chạy 30 phút bằng v1.0** với tải 330 Ω:

```powershell
python thu_log.py --logger $U1 --chi-logger --phut 30 --calib calib.json --ghi-chu "C6 330 ohm"
python bai_test_pc.py tan-so data/<thư mục>/logger.csv
```

**7c. Rút dây SDA** 2 giây rồi cắm lại trong lúc đang ghi (bài B6). Đọc code thì dự đoán Logger sẽ ngừng ra mẫu cho tới khi nhấn EN. Nếu đúng vậy, đây là lỗi thật để đưa vào báo cáo: đo trước, sửa, đo lại.

| Nếu sai | Làm gì |
|---|---|
| Không có `#PONG` | Sai cổng, hoặc U1 chưa nạp v1.0, hoặc monitor đang giữ cổng |
| Sai lệch khoảng 100 % (E_INA gần 0) | MOSFET không dẫn. Kiểm tra thứ tự G, S, D và mối hàn đế SOT-23 |
| E_INA lớn gấp 10 lần E_ref | MOSFET dẫn liên tục, D và S chập hoặc cắm sai |
| Lệch 5 đến 15 % ở cả hai mức | Kiểm tra lại V-tai, R-tai, `--v0`, và `calib.json` đã chép sang `v1.0` chưa |
| Chỉ mức 1 % lệch nhiều | Xem mẫu mất bằng `tan-so`, dây tới MOSFET ngắn lại |

**Ghi vào:** D6, D7, C2 (chạy 1 phút với `--cfg 4`), C6, C7, B6; V_tai ở *Thong so chung*.

---

## Bước 8: DUT v0.1, dây marker và dòng nền

**Tải code:**

```powershell
cd C:\iot1
git checkout code-day-du -- firmware/dut/v0.1_marker_test
```

Xong phải có file `firmware\dut\v0.1_marker_test\main\main.c`.

**Nạp DUT luôn theo thứ tự này:** tắt nguồn đo → rút JP1 → cắm USB → nạp → **rút USB** → cắm JP1 → bật nguồn đo.

```powershell
cd $IOT\firmware\dut\v0.1_marker_test
idf.py set-target esp32
idf.py -p $U3 flash
```

**8a. Kiểm tra dây.** JP2 rút, DUT chạy:

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --chi-logger --phut 2 --calib calib.json --ghi-chu "marker"
python bai_test_pc.py trich data/<thư mục>/logger.csv --gop-ms 50 --calib calib.json --ra marker.csv
```

Mở `marker.csv` bằng Excel, vẽ I_mA, S0, S1 theo t_s. Cứ khoảng 20 s: 10 xung S0 trong 10 s đầu, rồi S1 lên 1 suốt 10 s và dòng tăng.

**8b. Dòng nền.** Rút JP2, thay bằng đồng hồ thang µA nối giữa EN và GND, đọc I_EN (dự kiến khoảng 330 µA nếu R_EN = 10 kΩ):

```powershell
python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen"
python do_nen.py data/<thư mục> --i-en-ua 330 --calib calib.json
```

Thay 330 bằng số đọc được. Script in `I_nen = ...` và ghi vào `calib.json`.

| Nếu sai | Làm gì |
|---|---|
| Không có cạnh S0 hoặc S1 | Chưa chung GND, hoặc cắm nhầm chân. Đo GPIO26 của DUT: phải lên 3,3 V mỗi 20 s |
| S0 và S1 đổi chỗ | Đổi hai dây ở GPIO32 và GPIO33 |
| DUT không chạy khi rút USB | JP1 chưa cắm, hoặc JP2 còn cắm |
| Dòng nền vài chục mA | EN chưa xuống GND, chip vẫn chạy |
| Dòng nền vài mA | LED nguồn trên kit chưa gỡ |

**Ghi vào:** F1, A4 (làm khi DUT đang cắm USB), H1; I_EN và I_nền ở *Thong so chung*.

---

## Bước 9: DUT v0.2, thử Wi-Fi

**Tải code:**

```powershell
cd C:\iot1
git checkout code-day-du -- firmware/components firmware/dut/v0.2_wifi_udp
```

Xong phải có file `firmware\dut\v0.2_wifi_udp\main\main.c`.

Bản này in log qua USB nên **chỉ để xem, không đo năng lượng**. JP1 rút, giữ USB. U4 đang chạy Gateway v1.0.

```powershell
cd $IOT\firmware\dut\v0.2_wifi_udp
idf.py set-target esp32
idf.py -p $U3 flash monitor
```

Phải thấy `co IP`, sau đó mỗi 5 s một dòng `seq N: ACK (ACK n/m)`. Để 5 phút, n gần bằng m.

| Nếu sai | Làm gì |
|---|---|
| `mat ket noi, thu lai` lặp mãi | U4 chưa có điện, thiếu anten, hoặc sai mật khẩu |
| Nhiều `TIMEOUT` | Hai kit quá xa hoặc quá sát (dưới 20 cm), đổi kênh Wi-Fi |

**Ghi lại:** ảnh màn hình 10 dòng ACK liên tiếp.

---

## Bước 10: DUT v1.0, chạy thử

**Tải code:**

```powershell
cd C:\iot1
git checkout code-day-du -- firmware/components firmware/dut/v1.0
```

Xong phải có bốn file `sdkconfig.defaults.c0`, `.c1`, `.c2`, `.c2prof` trong `firmware\dut\v1.0`.

Build cả bốn bản một lần. Mỗi bản có thư mục build riêng nên không đè nhau:

```powershell
cd $IOT\firmware\dut\v1.0
idf.py -B build_c0  -D SDKCONFIG=sdkconfig.c0  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c0" build
idf.py -B build_c1  -D SDKCONFIG=sdkconfig.c1  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c1" build
idf.py -B build_c2  -D SDKCONFIG=sdkconfig.c2  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c2" build
idf.py -B build_c2p -D SDKCONFIG=sdkconfig.c2p -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c2prof" build
```

**10a. C2 có ngủ thật không.** JP1 rút, giữ USB:

```powershell
idf.py -B build_c2p -D SDKCONFIG=sdkconfig.c2p -p $U3 flash monitor
```

Sau hơn 3 phút DUT in bảng thống kê. Phải thấy dòng SLEEP chiếm phần lớn thời gian. Nếu SLEEP bằng 0: xem trong bảng lock nào đang giữ chip thức. Trong lúc chip ngủ, chữ trên monitor có thể bị vỡ, bình thường.

**10b. Chạy thử C0 trọn một lượt** theo đúng quy trình ở bước 11, coi như lượt nháp. Sau đó:

```powershell
cd $IOT\pc_tools\v1.0
python phan_tich_nang_luong.py data/<thư mục>
python bai_test_pc.py tan-so   data/<thư mục>/logger.csv
python bai_test_pc.py lich-gui data/<thư mục>/gateway.csv
```

Chỉ sang bước 11 khi lượt nháp đạt tất cả các dòng trong bảng "phải thấy" của bước 11.

**Ghi vào:** H5, G1, G2, E4, E7, H2, H3.

---

## Bước 11: chín lượt đo chính

**Tải code:** không cần, dùng bốn bản đã build ở bước 10. Chín lượt phải cùng một bản code, nên trong bước này **không** chạy `git fetch` hay `git checkout`. Ghi mã code vào sổ: `git rev-parse --short code-day-du` (hiện là `b2331ef`).

Thứ tự: **C0, C1, C2, C1, C2, C0, C2, C0, C1**. Xen kẽ để nhiệt độ phòng và giờ trong ngày không dồn vào một cấu hình. Mỗi lượt hết khoảng 45 phút, cả chín lượt khoảng 7 giờ. Suốt chín lượt không di chuyển kit, không đổi kênh, không sửa code U1 và U4.

Quy trình một lượt, ví dụ C2:

1. Nạp cấu hình cho U3 (theo thứ tự tắt nguồn, rút JP1... ở bước 8):
   ```powershell
   cd $IOT\firmware\dut\v1.0
   idf.py -B build_c2 -D SDKCONFIG=sdkconfig.c2 -p $U3 flash
   ```
2. Rút USB của U3. Cắm JP1 **và JP2**. Bật nguồn đo, chờ 5 phút. Đo V0 tại IN+ bằng đồng hồ.
3. Đo nền đầu lượt:
   ```powershell
   cd $IOT\pc_tools\v1.0
   python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen dau"
   python do_nen.py data/<thư mục nền đầu> --i-en-ua <I_EN> --calib calib.json
   ```
4. Gõ sẵn lệnh ghi (thay 3.30 bằng V0 vừa đo) nhưng **chưa nhấn Enter**. Rút JP2, rồi nhấn Enter ngay trong 3 giây:
   ```powershell
   python thu_log.py --logger $U1 --gateway $U4 --cau-hinh C2 --calib calib.json --v0 3.30 --phut 35
   ```
   Đừng nhấn Enter trước khi rút JP2. Khi EN còn ở GND, chân S0 thả nổi và Logger có thể ghi cạnh giả; thử trên dữ liệu giả lập, chỉ 3 cạnh giả đã làm hỏng bước đồng bộ. Nhấn muộn vài giây thì không sao, vì DUT chờ ít nhất 10 s mới bắt đầu đo.

   DUT tự nối Wi-Fi, chờ 10 s, đo 30 phút, gửi log về. Script tự dừng khi nhận `#LOG_END`, sau khoảng 31 phút.
5. Cắm lại JP2, đo nền cuối lượt như mục 3 với ghi chú "nen cuoi".
6. Phân tích ngay, đừng để dồn:
   ```powershell
   python phan_tich_nang_luong.py data/<thư mục>_C2
   python bai_test_pc.py tan-so data/<thư mục>_C2/logger.csv
   ```
7. Điền một dòng vào sheet *Luot do* rồi mới sang lượt sau.

**Lượt đạt khi:**

| Chỗ xem | Phải thấy | Nếu sai |
|---|---|---|
| `chat_luong.ok` | `true` | Đo lại lượt |
| `tan-so`, dòng `khong_mat_mau` | `DAT` | Mất vài mẫu trong 1,6 triệu: ghi số vào sổ. Mất trên 0,1 %: đo lại |
| `cua_so_s` | Khoảng 1800 | Thiếu log của DUT hoặc Logger dừng sớm |
| `mang.N_TX_CREATED` | 359 hoặc 360 | DUT reset giữa chừng, xem nguồn và tụ C1, C2, C3 |
| `mang.ti_le_nhan_pct` | ≥ 99 | Đưa kit lại gần, xem `rssi_tb_dbm` |
| `kiem_tra_GW_RX.khop` | `true` | Dây GW_RX lỏng. Lệch 1 đến 2 cạnh lúc khởi động thì ghi chú |
| `dong_bo.phan_du_max_us` | Dưới 1100 | Mất cạnh S0 hoặc có cạnh S0 giả lúc khởi động (mục 4). Giữ nguyên thư mục lượt đo, thường vẫn cứu được bằng cách lọc cạnh giả |
| Nền đầu và cuối | Lệch dưới 5 % hoặc dưới 50 µA | Ghi chú, nếu lặp lại thì tìm nguyên nhân trước khi đo tiếp |

**Dòng trung bình nên cỡ nào** (mức tham khảo đã ghi trong tài liệu dự án và nhật ký Tuần 12, không phải kết quả của nhóm): C0 khoảng 95 đến 100 mA, C1 khoảng 31 mA, C2 khoảng 3 đến 4 mA. Lệch vài chục phần trăm là chuyện thường với kit. Nhưng nếu C1 bằng C0, hoặc C2 bằng C1, thì chế độ ngủ chưa hoạt động: kiểm tra đã nạp đúng `build_cX` chưa, rồi làm lại 10a.

**Đo thêm sau chín lượt nếu còn thời gian:** G4 (giữ nút EN của U4 10 s rồi thả; đừng rút USB của U4 vì cổng COM sẽ mất và script dừng ghi), G5 (khoảng cách), E8, E9.

---

## Bước 12: tổng hợp

**Tải code:** không cần, `tong_hop.py` đã có từ bước 0.

```powershell
cd $IOT\pc_tools\v1.0
python tong_hop.py (Get-ChildItem data\*_C?\summary.json).FullName --out ket_qua.csv
```

Phải thấy ba dòng `C0 (n = 3): I_tb_mA = ... ± ...`, `C1 (n = 3)`, `C2 (n = 3)` và file `ket_qua.csv` có 9 dòng dữ liệu.

| Nếu sai | Làm gì |
|---|---|
| `KeyError: 'mang'` | Đã đưa nhầm lượt tải xung vào. Dùng đúng mẫu `*_C?` như trên |
| n nhỏ hơn 3 | Lượt có `ok = false` bị bỏ qua, phải đo lại |
| n lớn hơn 3 | Lượt nháp ở bước 10 còn trong `data`, chuyển nó sang `data\nhap` |
| Độ lệch chuẩn trên 10 % trung bình | Một lượt khác hẳn hai lượt kia, xem `dothi.png` của nó |

---

## 6. File CSV: đọc, kiểm tra, dùng thế nào

Mỗi lượt đo là một thư mục, tên do script tự đặt theo ngày giờ:

```
data\20261222_093015_C2\
  logger.csv      dòng điện và cạnh tín hiệu (U1)
  gateway.csv     gói tin và log của DUT (U4)
  meta.json       điều kiện đo: V0, k, I0, dòng nền, cấu hình
  summary.json    kết quả, có sau khi chạy phân tích
  dothi.png       dòng điện 30 s đầu
```

### logger.csv

File không có hàng tiêu đề, loại dòng nằm ở chữ đầu tiên:

```
#HDR,logger_v1.0,run_id=202612220,cfg=0x4125,r_shunt=0.100,pulse_pct=0,...
S,0,5012345,152
S,1,5013446,152
E,32,1,5013900
S,2,5014547,4860
#STAT,9088,1132,0
#END,run_id=202612220,samples=1636363,drop=0
```

| Dòng | Các cột | Ý nghĩa |
|---|---|---|
| `S` | số thứ tự, thời gian (µs), raw | Một mẫu dòng điện |
| `E` | chân, mức, thời gian (µs) | Một cạnh: 32 = S0, 33 = S1, 19 = GW_RX |
| `#STAT` | số mẫu 10 s, khoảng lớn nhất (µs), số mẫu mất | Thống kê mỗi 10 s |
| `#END` | tổng mẫu, tổng mất | Có dòng này nghĩa là kết thúc bình thường |

**Đổi raw ra mA:** mỗi bước 2,5 µV trên 0,1 Ω là 25 µA, nên `I (mA) = raw × 0,025`. Ví dụ raw = 152 là 3,8 mA. Sau đó hiệu chuẩn: `(3,8 − I0) / k`.

**Đổi thời gian ra tần số:** hai mẫu đầu cách nhau 5013446 − 5012345 = 1101 µs, tức 1 000 000 / 1101 ≈ 908 mẫu mỗi giây.

**Tính năng lượng:** mỗi khoảng là `V × I × Δt`, cộng tất cả lại. Phải dùng Δt lấy từ cột thời gian, không nhân với 1,1 ms cố định, vì chu kỳ thật của INA226 lệch tới 10 %. Script đã làm việc này.

### gateway.csv

| Dòng | Các cột |
|---|---|
| `G` | thời gian, run_id, số bản tin, RSSI, có trùng không (0/1) |
| `L` | run_id, thời gian, số bản tin, mã sự kiện của DUT |

Mã sự kiện: 0 khởi động, 1 bắt đầu đo, 2 bắt đầu kết nối, 3 có IP, 4 mất kết nối, 5 bắt đầu gửi, 6 nhận ACK, 7 hết giờ chờ, 8 lỗi gửi, 9 gửi xong, 10 kết thúc đo.

Thời gian ở dòng `L` là đồng hồ của DUT, khác đồng hồ Logger. Đừng tự so trực tiếp hai file; script phân tích ghép chúng bằng các cạnh S0.

### Bốn lệnh dùng với CSV

```powershell
cd $IOT\pc_tools\v1.0

# 1. Tần số lấy mẫu có đúng không, mất bao nhiêu mẫu, kèm biểu đồ phân bố
python bai_test_pc.py tan-so data/<lượt>/logger.csv

# 2. Lịch gửi 5 s và thời gian chờ ACK
python bai_test_pc.py lich-gui data/<lượt>/gateway.csv

# 3. Cắt giây 10 đến 40 ra file có tiêu đề để vẽ trong Excel
python bai_test_pc.py trich data/<lượt>/logger.csv --tu 10 --den 40 --calib calib.json --ra doan.csv

# 4. Cả lượt 30 phút, trung bình mỗi 100 ms, khoảng 18 000 dòng
python bai_test_pc.py trich data/<lượt>/logger.csv --gop-ms 100 --calib calib.json --ra ca_luot.csv
```

Với file của Logger v0.2, chu kỳ là 4,4 ms, thêm `--T 4400` vào lệnh `tan-so`.

File `trich` tạo ra có cột `t_s, I_mA, S0, S1, GW_RX`. Nếu Excel dồn mọi thứ vào một cột, thêm `--vn` để dùng dấu `;` và dấu phẩy thập phân. Vẽ: chọn cột t_s và I_mA → Insert → Scatter → Straight Lines.

**Ba điều tránh**

- Đừng mở `logger.csv` gốc của lượt 30 phút bằng Excel. File có khoảng 1,64 triệu dòng, Excel chỉ mở được 1 048 576 dòng nên mất đoạn cuối. Nếu lỡ bấm Save thì mất luôn dữ liệu.
- Đừng sửa tay file trong `data`. Cần sửa thì chép ra chỗ khác.
- Đừng dùng số trong `doan.csv` hay `ca_luot.csv` làm kết quả chính. Hai file đó để vẽ hình; kết quả lấy từ `summary.json`.

---

## 7. Lưu log và bằng chứng

Tạo thư mục `C:\iot1\ket_qua\buocNN\` cho từng bước, đặt vào đó ảnh màn hình, ảnh mạch và log dán ra. Tên file: `<mã bài>_lan<số>_<ngày>.txt` hoặc `.png`, ví dụ `C1_lan2_2212.txt`.

Mỗi bài test ghi một dòng vào sheet *Bai test*: giá trị đo được, đạt hay không, ngày, tên file log. Bài không đạt vẫn ghi, kèm nguyên nhân và cách sửa; đo lại thì thêm vào cột ghi chú chứ không xóa số cũ. Chép `docs\So_ket_qua_IoT-1.xlsx` sang `ket_qua\` rồi điền bản chép, vì lệnh Tải code có thể ghi đè bản trong `docs`.

**Cuối mỗi buổi, nén và đưa lên Drive của nhóm:**

```powershell
cd C:\iot1
Compress-Archive -Force -Path ket_qua, pc_tools\v1.0\data, pc_tools\v1.0\calib.json -DestinationPath C:\iot1\tra_ket_qua_buoi1.zip
```

Trước bước 7 chưa có `calib.json` hoặc `data` thì bỏ phần đó khỏi lệnh. Từ bước 4 và 5, gửi thêm các file `.csv` trong `pc_tools\v0.2`.

**Trả lại cho nhóm khi xong việc**

- [ ] `So_ket_qua_IoT-1.xlsx` đã điền
- [ ] Thư mục `ket_qua` (ảnh mạch, ảnh màn hình, log dán ra)
- [ ] Thư mục `data` đầy đủ của mọi lượt, kể cả lượt không đạt
- [ ] `calib.json`, `ket_qua.csv`
- [ ] Danh sách chỗ đã sửa trong code hoặc trong mạch, nếu có. Lấy nhanh bằng `git diff > ket_qua\sua_code.txt`

Đừng gửi mỗi ảnh chụp số cuối. Nhóm cần `logger.csv` và `gateway.csv` để tính lại và vẽ hình.

---

## 8. Kết quả đưa vào phần nào của nhật ký

Ghi vào tuần nhóm thực sự làm bước đó. Tuần 16 là 21 đến 27/12, Tuần 17 là 28/12 đến 03/01.

| Bước | Đưa vào báo cáo | Đối chiếu với |
|---|---|---|
| 0 | Kiểm thử phần mềm, ghi rõ dữ liệu giả lập | Bảng 13.6 |
| 1 | V0, sụt áp, độ trôi | Bảng 12.5 bước 1 |
| 2 | Ảnh đọc đúng ID | Bảng 12.5 bước 2, Bảng 13.9 |
| 3 | Bảng tần số, bảng quét chu kỳ mẫu, nhiễu, timer, thanh ghi | Góp ý của thầy; Bảng 12.2, 13.4 |
| 4 | Bảng 4 mức tải, k, I0 | Bảng 12.3 mục 1, Bảng 12.5 bước 3 |
| 5, 7b | 30 phút, khoảng lớn nhất, mẫu mất | Yêu cầu ≤ 10 ms và ≥ 30 phút |
| 7a | Sai lệch ở 10 % và 1 % | Bảng 12.3 mục 2, yêu cầu ≤ 5 % |
| 8 | Dòng nền, I_EN | Bảng 12.3 mục 3, Bảng 12.5 bước 5 |
| 10 | GW_RX khớp, bảng SLEEP | Bảng 12.5 bước 6 và 7 |
| 11, 12 | Bảng chín lượt, bảng C0/C1/C2, đồ thị dòng | Kết quả chính của đề tài |

Phần này do nhóm viết. Người chạy test chỉ cần điền sổ và gửi log.

---

## 9. Lỗi hay gặp

| Hiện tượng | Nguyên nhân | Cách xử lý |
|---|---|---|
| `idf.py` không nhận | Mở nhầm PowerShell thường | Mở ESP-IDF 5.3 PowerShell |
| `could not open port` | Monitor hoặc script khác đang giữ cổng | `Ctrl+]` ở monitor, đóng chương trình kia |
| Không hiện cổng COM | Cáp chỉ sạc, hoặc thiếu driver | Đổi cáp có dây dữ liệu, cài driver CP210x |
| Ký tự lạ | Sai baud | v0.1, v0.2 và bản test: 115200. v0.3, v1.0, Gateway v1.0: 921600 |
| Build lỗi sau khi chép thư mục | Thư mục `build` cũ còn đường dẫn cũ | `idf.py fullclean` rồi build lại |
| Build báo không tìm thấy `iot1_protocol.h` | Thiếu thư mục dùng chung | `git checkout code-day-du -- firmware/components` |
| Build lỗi đường dẫn quá dài hoặc có dấu cách | Code không nằm ở `C:\iot1` | Clone lại vào `C:\iot1` |
| Kit reset liên tục, `Brownout detector` | Nguồn sụt khi phát Wi-Fi | Dây nguồn ngắn hơn, kiểm tra C1, C2, C3 |
| Đang ghi thì hết ra mẫu | Một lần đọc I²C lỗi làm kẹt ALERT (bài B6) | Nhấn EN trên U1, đo lại lượt |
| `can it nhat 4 cap canh de dong bo` | Không có log của DUT, hoặc mất dây S0 | Tìm `#LOG_END` trong gateway.csv và dòng `E,32` trong logger.csv |
| `ok: true` nhưng `tan-so` báo mất mẫu | Script phân tích v1.0 chưa bắt được loại mất mẫu này | Tin kết quả của `tan-so` |

Khi hỏi lại, gửi kèm: đang ở bước nào, lệnh đã gõ, 20 dòng cuối trên màn hình, ảnh mạch.
