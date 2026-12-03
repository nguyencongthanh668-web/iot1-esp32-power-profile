# Hướng dẫn code IoT-1: nạp cho board nào, dùng tuần nào, vận hành ra sao

Tài liệu này tổng hợp toàn bộ code của đề tài IoT-1. Mỗi chương trình có nhiều phiên bản; phiên bản sau bổ sung đúng phần mà phiên bản trước còn thiếu, để mỗi tuần nhóm chỉ thêm một lớp chức năng và kiểm tra được ngay trên phần cứng. Bản v1.0 là bản hoàn chỉnh dùng cho chiến dịch đo và báo cáo.

## 1. Board và chương trình

| Board | Vai trò | Thư mục firmware | Cấp nguồn khi đo |
|---|---|---|---|
| U1 – kit ESP32 thứ nhất | Logger: đọc INA226, bắt cạnh marker | `firmware/logger/` | USB nối PC (giữ suốt lượt đo) |
| U3 – kit ESP32 thứ hai | DUT: node được đo | `firmware/dut/` | 3,3 V qua shunt vào chân 3V3, **rút USB** |
| U4 – kit ESP32 thứ ba | Gateway: SoftAP, nhận UDP, trả ACK | `firmware/gateway/` | USB nối PC (giữ suốt lượt đo) |
| PC | Thu log, hiệu chuẩn, phân tích | `pc_tools/` | — |

Dán nhãn U1, U3, U4 lên ba kit ngay khi nhận hàng để không nạp nhầm.

## 2. Bảng tổng hợp file code

| Thư mục | Chạy trên | Tuần | Mục đích | Mốc kiểm soát |
|---|---|---|---|---|
| `firmware/components/iot1_protocol` | DUT, Gateway | 13 | Định dạng gói protocol_v1 dùng chung (DATA 64 byte, ACK, LOG) | build được |
| `pc_tools/v0.1/gia_lap_don_gian.py` | PC | 13 | Tạo dữ liệu giả lập có đáp án | — |
| `pc_tools/v0.1/phan_tich_v01.py` | PC | 13 | Tích phân năng lượng tối thiểu, kiểm tra khoảng mẫu | khớp đáp án giả lập |
| `firmware/gateway/v0.1_softap_ack` | U4 | 13–14 | SoftAP cố định, trả ACK, in log | điện thoại/PC thấy SSID, nhận ACK |
| `firmware/logger/v0.1_i2c_id` | U1 | 14 | Quét I²C, đọc ID INA226, in dòng 1 lần/s | **G1**: 0x5449 / 0x2260 |
| `firmware/logger/v0.2_polling` | U1 | 14 | Đọc liên tục bằng polling (0x4325), CSV 115 200 baud | hiệu chuẩn tĩnh chạy được |
| `pc_tools/v0.2/doc_serial.py` | PC | 14 | Ghi nguyên văn một cổng USB ra file | — |
| `pc_tools/v0.2/hieu_chuan.py` | PC | 14 | Ước lượng k, I₀ từ 4 mức tải | phần dư nhỏ |
| `pc_tools/v0.2/phan_tich_v02.py` | PC | 14 | Thêm hiệu chuẩn, trừ dòng nền, V_DUT, đếm cạnh | — |
| `firmware/logger/v0.3_alert_isr` | U1 | 14 | Ngắt ALERT, 0x4125 (1,1 ms), 921 600 baud, bắt cạnh S0/S1/GW_RX | **G2**: 30 phút, khoảng mẫu ≤ 10 ms, không mất mẫu |
| `firmware/dut/v0.1_marker_test` | U3 | 14 | Marker theo mẫu biết trước, chưa Wi-Fi | logger ghi đủ cạnh; đo nền |
| `firmware/dut/v0.2_wifi_udp` | U3 | 15 | Kết nối Gateway, UDP 5 s, ACK, marker (có log UART) | tích hợp mạng (I6) |
| `firmware/gateway/v1.0` | U4 | 15–17 | GW_RX, loại gói trùng, CSV, nhận log DUT, cấu hình beacon/DTIM | **G3**: cạnh GW_RX = RX_UNIQUE |
| `firmware/logger/v1.0` | U1 | 15–17 | Lệnh START/STOP/CFG/PULSE từ PC, tải xung LEDC, #HDR/#END | tải xung ≤ 5 % |
| `firmware/dut/v1.0` | U3 | 15–17 | C0/C1/C2, esp_timer, log RAM, t_rc, giữ marker khi ngủ | **G4**, **G5** |
| `pc_tools/v1.0/*` | PC | 15–17 | Thu 2 cổng, đo nền, hiệu chuẩn, phân tích theo pha, tổng hợp | **G6** |

## 3. Lộ trình phát triển lũy tiến

Mỗi bước giữ định dạng dữ liệu cũ (`S,idx,t_us,raw` và `E,pin,level,t_us`), nên script của tuần trước vẫn đọc được dữ liệu của tuần sau.

### Logger (U1)

| Phiên bản | Thêm gì | Hạn chế còn lại (lý do có bản sau) |
|---|---|---|
| v0.1 | I²C, đọc ID, đọc shunt 1 lần/s | Không đo liên tục |
| v0.2 | Polling cờ CVRF, 0x4325 (4,4 ms), CSV, thống kê 10 s | Polling tốn CPU; timestamp lấy lúc đọc xong; 115 200 baud không đủ cho 1,1 ms; chưa bắt marker |
| v0.3 | ISR ALERT + task notify; task đọc ở core 1, task ghi ở core 0; hàng đợi; 0x4125; 921 600 baud; ngắt hai cạnh S0/S1/GW_RX; đếm mất mẫu | Chưa điều khiển từ PC, chưa có tải xung, ghi ngay khi bật |
| v1.0 | Lệnh START/STOP/CFG/PULSE/PING; tải xung LEDC 50 Hz (D = 10 %, 1 %); #HDR có run_id, #END có tổng mẫu và số mẫu mất | — |

### DUT (U3)

| Phiên bản | Thêm gì | Hạn chế còn lại |
|---|---|---|
| v0.1 | Marker theo mẫu cố định, pha nghỉ / bận để thấy dòng thay đổi | Chưa có mạng |
| v0.2 | Wi-Fi STA, UDP 64 byte mỗi 5 s, chờ ACK 1 s, S0/S1 | Chỉ WIFI_PS_NONE; log UART làm sai phép đo; không có cửa sổ đo, không đo t_rc |
| v1.0 | C0/C1/C2 qua Kconfig, esp_pm (C2), esp_timer + task Blocked, log RAM gửi sau cửa sổ đo, DISCONNECT/GOT_IP, `gpio_sleep_sel_dis` | — |

### Gateway (U4)

| Phiên bản | Thêm gì | Hạn chế còn lại |
|---|---|---|
| v0.1 | SoftAP kênh 6, beacon 100 TU, DTIM 1; trả ACK | Không có GW_RX, không loại trùng, log dạng chữ |
| v1.0 | Cấu hình qua menuconfig; xung GW_RX 50 µs; RX_UNIQUE/RX_DUP/RX_BAD; CSV; chuyển tiếp log DUT | — |

### Script PC

| Phiên bản | Thêm gì |
|---|---|
| v0.1 | Tích phân hình thang, dòng trung bình, khoảng mẫu, mẫu thiếu; dữ liệu giả lập |
| v0.2 | Ghi cổng USB; hiệu chuẩn k, I₀; trừ dòng nền; V_DUT = V₀ − I·R; đếm cạnh; trung bình từng 60 s |
| v1.0 | Thu đồng thời logger + Gateway và gửi lệnh; meta.json; đo nền có hiệu chỉnh dòng EN; đồng bộ đồng hồ DUT → logger (hồi quy, kiểm tra phần dư); năng lượng theo pha; mJ/bản tin; duty; t_rc; kiểm chứng tải xung; tổng hợp C0/C1/C2; 6 kiểm thử tự động |

## 4. Cài đặt

1. ESP-IDF **v5.3** (tối thiểu v5.2 vì logger dùng driver `i2c_master` mới). Cài theo hướng dẫn chính thức, dùng "ESP-IDF Terminal".
2. Python 3.10 trở lên; trong `pc_tools/`: `pip install -r requirements.txt`.
3. Driver CP2102 cho Windows để kit hiện cổng COM.

## 5. Cách nạp firmware

Lệnh chung (thay `COMx` bằng cổng của đúng kit, xem Device Manager):

```
cd firmware/<board>/<phien_ban>
idf.py set-target esp32
idf.py build
idf.py -p COMx flash monitor        # Ctrl+] để thoát monitor
```

**DUT v1.0 – chọn cấu hình.** Mỗi cấu hình build vào thư mục riêng để không lẫn sdkconfig:

```
cd firmware/dut/v1.0
idf.py -B build_c0 -D SDKCONFIG=sdkconfig.c0 -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c0" build
idf.py -B build_c1 -D SDKCONFIG=sdkconfig.c1 -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c1" build
idf.py -B build_c2 -D SDKCONFIG=sdkconfig.c2 -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c2" build
idf.py -B build_c2 -D SDKCONFIG=sdkconfig.c2 -p COMx flash       # nạp cấu hình C2
```

`sdkconfig.defaults.c2prof` chỉ dùng cho bước I7 (có cắm USB, chạy 3 phút, in `esp_pm_dump_locks`).

**Trình tự bắt buộc khi nạp DUT:** tắt nguồn đo → cắm USB vào kit DUT → nạp → rút USB → bật nguồn đo. Không bao giờ cắm USB của DUT khi nguồn đo đang bật.

**Gateway v1.0:** đổi kênh, beacon, DTIM bằng `idf.py menuconfig` → "IoT-1 Gateway". Giá trị mặc định: kênh 6, 100 TU, DTIM 1.

## 6. Vận hành theo tuần

### Tuần 13 (30/11–06/12) – chưa có phần cứng
- Build thử tất cả thư mục firmware, sửa lỗi build nếu có (code chưa được build trên máy nhóm).
- `cd pc_tools/v0.1`, `python gia_lap_don_gian.py sim.csv --giay 60`, `python phan_tich_v01.py sim.csv` → kết quả phải gần đáp án in ra.
- `cd pc_tools/v1.0`, `python -m unittest discover -s tests -v` → 6 kiểm thử đạt.
- Nếu có sẵn một kit: nạp `gateway/v0.1_softap_ack`, kiểm tra điện thoại thấy SSID IOT1_GW.

### Tuần 14 (07–13/12) – lắp mạch, G1, G2
1. **I1–I2:** nạp `logger/v0.1_i2c_id` cho U1 → monitor phải in "DAT" (G1).
2. **I3 – hiệu chuẩn tĩnh:** nạp `logger/v0.2_polling`. Với mỗi tải (hở, 3,3 kΩ, 330 Ω, 33 Ω): ghi 60 s bằng `python pc_tools/v0.2/doc_serial.py COMx r33.csv --baud 115200 --giay 60`, đồng thời đọc đồng hồ. Sau đó `python pc_tools/v0.2/hieu_chuan.py hotai.csv:0 r3k3.csv:<mA> r330.csv:<mA> r33.csv:<mA>` → `calib.json`.
3. **G2:** nạp `logger/v0.3_alert_isr`, ghi 30 phút với tải 330 Ω (`--baud 921600 --giay 1800`), chạy `phan_tich_v02.py` → khoảng mẫu lớn nhất ≤ 10 ms, mẫu thiếu = 0, dòng `#STAT` drop = 0. Không đạt thì đổi `INA_CFG` sang 0x4325 và ghi lại lý do.
4. **I5 – DUT và dòng nền:** chuẩn bị kit DUT (gỡ LED), nạp `dut/v0.1_marker_test`, rút USB, nối vào mạch đo. Nối EN–GND, ghi 60 s → dòng nền; đo dòng dây EN–GND bằng thang µA. Bỏ dây EN, ghi 2 phút → logger phải có 20 cạnh S0 và 2 cạnh S1 mỗi 20 s.

### Tuần 15 (14–20/12) – tích hợp mạng, G3, G4, G5
1. Nạp `logger/v1.0` cho U1, `gateway/v1.0` cho U4.
2. **Tải xung:** tháo DUT, lắp MOSFET + 33 Ω, `python thu_log.py --logger COM5 --chi-logger --phut 5 --tai-xung 10 --v-tai <V> --r-tai <Ω>` rồi `python phan_tich_nang_luong.py data/<run> --tai-xung` → sai lệch ≤ 5 %. Lặp với `--tai-xung 1`.
3. **I6:** nạp `dut/v0.2_wifi_udp` (có USB để xem log) → kiểm tra ACK; sau đó nạp `dut/v1.0` C0 chạy thử 10 phút qua `thu_log.py` → số cạnh GW_RX = RX_UNIQUE (G3).
4. **I7:** nạp `sdkconfig.defaults.c2prof`, xem `esp_pm_dump_locks` có thời gian ngủ khác 0 (G4).
5. **Chiến dịch đo:** 3 cấu hình × 3 lượt, thứ tự luân phiên (mục 7).

### Tuần 16 (21–27/12) – phân tích
- `python phan_tich_nang_luong.py data/<run>` cho từng lượt → `summary.json`, `dothi.png`.
- `python tong_hop.py data/*/summary.json --out ket_qua.csv` → bảng C0/C1/C2 (trung bình ± độ lệch chuẩn) đưa vào báo cáo (G6).

### Tuần 17 – đóng gói
- Gắn tag `v1.0` trên GitHub; README ghi commit dùng cho từng lượt (đã nằm trong meta.json).

## 7. Quy trình một lượt đo chính

1. Nạp DUT cấu hình cần đo (mục 5), rút USB khỏi DUT.
2. Cắm U1 và U4 vào PC; bật nguồn đo với **EN của DUT nối GND**, chờ 5 phút (tụ hóa ổn định).
3. `python thu_log.py --logger COM5 --chi-logger --phut 1 --ghi-chu "nen dau"` → đo nền đầu lượt.
4. `python do_nen.py data/<run_nen_dau> --i-en-ua <µA> --calib calib.json`.
5. Chạy `python thu_log.py --logger COM5 --gateway COM6 --cau-hinh C2 --calib calib.json --v0 <V0> --phut 35`, **sau đó** tháo dây EN–GND để DUT khởi động.
6. DUT tự kết nối, chờ 10 s, đo 30 phút, gửi log; script tự dừng khi thấy `#LOG_END`.
7. Nối lại EN–GND, đo nền cuối lượt (bước 3). Nếu lệch > 5 % so với đầu lượt thì ghi lại và xem xét P4.
8. `python phan_tich_nang_luong.py data/<run>`; lượt có `chat_luong.ok = false` phải đo lại.

## 8. Định dạng dữ liệu

| Nguồn | Dòng | Ý nghĩa |
|---|---|---|
| Logger | `S,idx,t_us,raw` | Mẫu INA226; raw × 2,5 µV / 0,1 Ω = dòng |
| Logger | `E,pin,level,t_us` | Cạnh của S0 (32), S1 (33), GW_RX (19) |
| Logger | `#HDR`, `#STAT`, `#END` | Cấu hình; thống kê 10 s; tổng mẫu và mẫu mất |
| Gateway | `G,t_us,run_id,seq,rssi,dup` | Gói DATA nhận được |
| Gateway | `L,run_id,t_us,seq,event` | Log RAM của DUT (event: 0 BOOT, 1 RUN_START, 2 CONNECT_START, 3 GOT_IP, 4 DISCONNECT, 5 TX_START, 6 ACK_RX, 7 TIMEOUT, 8 SEND_ERR, 9 TX_END, 10 RUN_END) |
| PC | `meta.json` | run_id, cấu hình, V₀, k, I₀, dòng nền, commit git |
| PC | `summary.json` | Kết quả phân tích một lượt |

## 9. Lỗi thường gặp

| Hiện tượng | Nguyên nhân thường gặp | Cách xử lý |
|---|---|---|
| Không thấy 0x40 khi quét I²C | Sai SDA/SCL, INA226 chưa có nguồn | Kiểm tra dây GPIO21/22 và 3V3 của logger |
| `#STAT` có drop > 0 | UART hoặc task ghi không kịp | Kiểm tra baud 921 600; dùng `CFG 4` (0x4325) |
| Không có cạnh S0 trên logger | Chưa nối chung GND, sai chân | Đo GPIO25 của DUT bằng đồng hồ |
| Số cạnh GW_RX ≠ RX_UNIQUE | Thiếu dây GW_RX hoặc R3 | Kiểm tra GPIO25 Gateway → 1 kΩ → GPIO19 logger |
| Phân tích báo "can it nhat 4 cap canh" | Thiếu log DUT (Gateway chưa nhận LOG) | Kiểm tra `#LOG_END` trong gateway.csv; DUT có IP sau lượt đo |
| Dòng C2 không thấp hơn C1 | Có PM lock giữ chip thức | Chạy `c2prof`, đọc `esp_pm_dump_locks` |

## 10. Trạng thái kiểm thử

- Script PC (v0.1, v0.2, v1.0) đã chạy trên dữ liệu giả lập; 6 kiểm thử tự động của v1.0 đạt.
- Firmware **chưa được build và chạy trên phần cứng**. Tuần 13 phải build tất cả thư mục, ghi log build vào `evidence/` và sửa lỗi nếu có trước khi dùng.
