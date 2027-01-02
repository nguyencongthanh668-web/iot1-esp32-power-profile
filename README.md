# iot1-esp32-power-profile

Hồ sơ công suất node Wi-Fi IoT dùng ESP32 (đề tài IoT-1, học phần Kỹ thuật Vi xử lý, Nhóm 3, lớp 176032).

Hệ đo so sánh ba cấu hình quản lý điện năng của một node ESP32 gửi UDP 64 byte mỗi 5 s:
C0 (WIFI_PS_NONE), C1 (WIFI_PS_MIN_MODEM), C2 (MIN_MODEM + automatic light-sleep).

## Kết quả chính

| | C0 | C1 | C2 |
|---|---|---|---|
| Dòng trung bình, ba lượt 30 phút (mA) | 99,03 | 28,71 | 9,61 |
| Năng lượng mỗi bản tin (mJ) | 1623 | 471 | 158 |
| So với C0 | mốc | giảm 71,0 % | giảm 90,3 % |

52 trên 55 bài kiểm thử đạt, 3 bài không bắt buộc chưa chạy. Số đo và ảnh theo ngày: `docs/ket_qua/`. Các lần đo sai và cách sửa: `docs/NHAT_KY_LOI_VA_SUA.md`.

## Phần cứng

| Ký hiệu | Vai trò |
|---|---|
| U3 | Kit ESP32 38 chân làm node được đo (DUT), cấp 3,3 V vào chân 3V3 qua shunt, rút USB khi đo |
| U2 | Module INA226, shunt 0,1 Ω, cấu hình 0x4125 (chỉ đo shunt, liên tục, 1,1 ms/mẫu) |
| U1 | Kit ESP32 logger: Wi-Fi tắt, đọc INA226 bằng ngắt ALERT, bắt cạnh S0/S1/GW_RX |
| U4 | Kit ESP32 Gateway: SoftAP, nhận UDP, trả ACK, xung GW_RX |

Sơ đồ nguyên lý và BOM: thư mục `hardware/`.

## Cấu trúc thư mục

```
firmware/dut        firmware node đo, sdkconfig.defaults.c0/.c1/.c2
firmware/logger     firmware logger INA226
firmware/gateway    firmware Gateway SoftAP
pc_tools            thu log, phân tích năng lượng, đồng bộ, tests
hardware            file Proteus, hình xuất, BOM
docs                nhật ký, protocol_v1, quy trình lượt đo (SOP)
data                dữ liệu thô theo run_id (kèm meta.json)
evidence            ảnh, log minh chứng
```

## Build và nạp (ESP-IDF)

```
cd firmware/dut
idf.py set-target esp32
idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.c2" build
idf.py -p COMx flash
```

Với DUT: tắt nguồn đo → cắm USB → nạp → rút USB → bật nguồn đo.

## Phân tích

```
cd pc_tools
python -m unittest discover -v
python phan_tich_nang_luong.py data/<run_id>
```

## Quy ước làm việc

- Mỗi giai đoạn làm trên một nhánh `feature/<tuan-phan-viec>`. `main` chỉ nhận mã đã build và chạy được trên kit.
- Commit: `<loai>(<phan>): <mo ta>`, loại là `feat`, `fix`, `docs`, `test`, `data`, `refactor`.
  Ví dụ: `feat(logger): doc INA226 bang ngat ALERT`.
- Không commit file build (`build/`), file `sdkconfig` sinh ra hoặc dữ liệu thô lớn hơn 50 MB (dùng Git LFS hoặc lưu thư mục chung, ghi đường dẫn trong `meta.json`).

## Phân công

| Thành viên | Phần |
|---|---|
| Nguyễn Công Thành | Gateway, phần mạng của DUT, quản lý kho |
| Bùi Minh Trí | Logger, script phân tích |
| Mai Tiến Quang | Cấu hình C0/C1/C2, quản lý điện năng |
| Đỗ Đức Hiếu | Nguồn, INA226, hiệu chuẩn |
| Nguyễn Trọng Nghĩa | BOM, tài liệu, điều phối |

## Trạng thái

- [x] Thiết kế phần cứng phương án kit (30/11, cập nhật 03/12)
- [x] Firmware DUT, logger, Gateway v1.0
- [x] Firmware gom tin v1.1 (DUT, Gateway), chạy trên kit ngày 29/12
- [x] Firmware DUT v1.2 tự nối lại, chạy trên kit ngày 02/01
- [x] Lắp mạch, hiệu chuẩn, tải xung (G1, G2)
- [x] Đo C0, C1, C2, mỗi cấu hình ba lượt 30 phút (29/12 đến 02/01)
- [x] Đo có gom tin và DTIM 10 (T1 đến T4)
- [x] G4: C1, C2 đạt với v1.0; C0 đạt với v1.2 (30/30), không đạt với v1.0
