# iot1-esp32-power-profile

Hồ sơ công suất node Wi-Fi IoT dùng ESP32 (đề tài IoT-1, học phần Kỹ thuật Vi xử lý, Nhóm 5, lớp 176032).

Hệ đo so sánh ba cấu hình quản lý điện năng của một node ESP32 gửi UDP 64 byte mỗi 5 s:
C0 (WIFI_PS_NONE), C1 (WIFI_PS_MIN_MODEM), C2 (MIN_MODEM + automatic light-sleep).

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
firmware/components/iot1_protocol   protocol_v1 dùng chung (gói DATA 64 byte, ACK, LOG)
firmware/logger/v0.1 … v1.0         firmware logger U1 (INA226, marker)
firmware/dut/v0.1 … v1.0            firmware node đo U3 (C0/C1/C2)
firmware/gateway/v0.1, v1.0         firmware Gateway U4 (SoftAP, ACK, GW_RX)
pc_tools/v0.1, v0.2, v1.0           script PC: thu log, hiệu chuẩn, phân tích, kiểm thử
hardware                            file Proteus, hình xuất, BOM
docs                                nhật ký, hướng dẫn code (docs/HUONG_DAN_CODE.md)
data                                dữ liệu thô theo run_id (kèm meta.json)
evidence                            ảnh, log minh chứng
```

Mỗi chương trình có nhiều phiên bản, phiên bản sau thêm đúng phần phiên bản trước còn thiếu.
Bảng "code nào nạp cho board nào, dùng tuần nào, vận hành ra sao" ở **docs/HUONG_DAN_CODE.md**.

## Build và nạp (ESP-IDF v5.3)

```
cd firmware/logger/v1.0
idf.py set-target esp32
idf.py build
idf.py -p COMx flash monitor
```

DUT v1.0 chọn cấu hình C0/C1/C2 bằng `sdkconfig.defaults.cX` (xem hướng dẫn, mục 5).
Với DUT: tắt nguồn đo → cắm USB → nạp → rút USB → bật nguồn đo.

## Phân tích

```
cd pc_tools/v1.0
pip install -r ../requirements.txt
python -m unittest discover -s tests -v
python thu_log.py --logger COM5 --gateway COM6 --cau-hinh C2 --calib calib.json --v0 3.30
python phan_tich_nang_luong.py data/<run_id>
python tong_hop.py data/*/summary.json
```

## Quy ước làm việc

- `main` chỉ nhận mã đã build và chạy được; làm trên nhánh `feature/<phan-viec>`, mở pull request, một thành viên khác duyệt.
- Commit: `<loai>(<phan>): <mo ta>`, loại là `feat`, `fix`, `docs`, `test`, `data`, `refactor`.
  Ví dụ: `feat(logger): doc INA226 bang ngat ALERT`.
- Mỗi mốc G1–G9 gắn tag `g1`…`g9`.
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
- [x] Firmware DUT, logger, Gateway v0.1–v1.0 (viết 03/12, chưa build trên máy nhóm)
- [x] Script PC v0.1–v1.0, 6 kiểm thử tự động đạt trên dữ liệu giả lập
- [ ] Lắp mạch, hiệu chuẩn, tải xung (G1, G2)
- [ ] Đo 3 cấu hình × 3 lượt (G5)
