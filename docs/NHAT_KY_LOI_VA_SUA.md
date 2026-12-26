# Nhật ký các lần đo sai và cách sửa, đề tài IoT-1

Dùng khi viết báo cáo. **Mọi lần đo sai, đo hỏng, đoán sai và lần sửa đều phải có trong báo cáo**, không chỉ kết quả cuối. Cập nhật lần cuối: 27/12/2026.

Trạng thái: **Đã xác nhận** = đo lại thấy hết lỗi. **Đã sửa, chờ đo** = đã sửa nhưng chưa thử trên mạch thật. **Chưa sửa** = vẫn còn.

## 1. Bảng tóm tắt

| # | Ngày | Bài | Sai thế nào | Trạng thái |
|---|---|---|---|---|
| 1 | 22/12 | I5 | Script không phát hiện 225 mẫu mất khi số thứ tự vẫn liền | Chưa sửa trong `quality()`; `tan-so` phát hiện được |
| 2 | 24/12 | (lắp mạch) | INA226 mất kết nối vì dây cắm khác phía rãnh breadboard | Đã xác nhận |
| 3 | 24/12 | (build) | Hướng dẫn thiếu lệnh tải `firmware/components`, build báo lỗi | Đã xác nhận |
| 4 | 24/12 | E3 | Lần 1 đếm nút ra 18 thay vì 20 | Lần 2 đúng 20; nguyên nhân lần 1 chưa rõ |
| 5 | 24/12 | E6 | Dự đoán sai: `vTaskDelay` không trôi | Ghi theo số đo |
| 6 | 24–25/12 | C1, C4 | Xung ALERT thừa, độ rung lớn | Đã xác nhận |
| 7 | 25/12 | C1 | Lượt thử điện trở đầu tiên không có tác dụng vì cắm sai | Đã xác nhận |
| 8 | 26/12 | C2, G3 | Cổng chạy 115200 thay vì 921600, log trống | Đã xác nhận |
| 9 | 26/12 | B6 | Logger đứng hẳn sau khi rút SDA | Đã sửa, chờ đo |
| 10 | 26/12 | F1 | Không thấy xung S0, S1 nào | Đã xác nhận |
| 11 | 26/12 | C6, C7 | Lần 1 thiếu 16 mẫu | Lần 2 đạt; bộ đệm USB đã tăng, chờ đo |
| 12 | 26/12 | H2 | Script ra sai số 212 s | Đã sửa, chờ chạy trên log thật |
| 13 | 26/12 | G1, G2 | Đếm 357 thay vì 359 gói | Đã sửa, chờ chạy trên log thật |
| 14 | 26/12 | H2, C3 | Đồng hồ U3 kém đều khi chạy C2 | Chưa sửa, là giới hạn |

## 2. Chi tiết từng lỗi

### 1. I5: script bỏ sót mẫu bị ghi đè (22/12, dữ liệu giả lập)
- **Kết quả sai:** không đạt ở `pc_tools` v1.0. Hàm `quality()` chỉ nhìn số thứ tự mẫu, nên không thấy 225 mẫu mất.
- **Cách xử lý:** dùng thêm lệnh `bai_test_pc.py tan-so`, lệnh này nhìn khoảng cách thời gian. Hàm `quality()` chưa sửa.

### 2. INA226 mất kết nối (24/12)
- **Hiện tượng:** `loi doc I2C`, không thấy địa chỉ 0x40.
- **Nguyên nhân:** cắm dây khác phía rãnh giữa của breadboard nên hở mạch.
- **Sửa:** cắm lại đúng phía. Sau đó B1–B5 đạt.

### 3. Thiếu thư mục dùng chung khi build (24/12)
- **Hiện tượng:** `EXTRA_COMPONENT_DIRS doesn't exist`.
- **Nguyên nhân:** hướng dẫn gốc thiếu lệnh tải `firmware/components`.
- **Sửa:** thêm lệnh, xóa `build`, build lại được.

### 4. E3: đếm nút sai lần 1 (24/12)
- **Lần 1:** 18 ở các mức 1 đến 50 ms, 19 ở mức 0 ms; rung dài nhất 327 µs.
- **Lần 2:** đúng 20 ở mọi mức.
- **Nguyên nhân:** chưa xác định. Mức 50 ms cũng thiếu 2, nên có thể do bấm thiếu, đây chỉ là phỏng đoán.

### 5. E6: dự đoán sai về vTaskDelay (24/12)
- **Dự đoán:** `vTaskDelay` trôi nhiều nhất.
- **Đo được:** trôi 0 µs sau 200 vòng ở 5, 10, 30 ms.
- **Giải thích:** phần xử lý giả 0,3 ms ngắn hơn một nhịp hệ thống (1 ms).

### 6. C1, C4: xung ALERT thừa (24 và 25/12)

| | Khoảng ngắn trong 10 000 mẫu | Độ rung σ (µs) | f (Hz) |
|---|---|---|---|
| 24/12, chưa có điện trở | 34 / 37 / 42 | 47,3 / 49,4 / 52,6 | 894,2 / 894,5 / 894,9 |
| 25/12, chưa có điện trở, lần 1 (1 lượt) | 16 | 32,5 | 892,6 |
| 25/12, chưa có điện trở, lần 2 | 26 / 20 / 18 | 41,5 / 36,4 / 34,5 | 893,5 / 893,0 / 892,8 |
| 25/12, điện trở cắm sai chỗ (lỗi 7) | 18 / 22 / 20 | 34,5 / 38,1 / 36,3 | 892,8 / 893,2 / 893,0 |
| 25/12, tháo điện trở ra | 23 / 22 / 18 | 38,9 / 38,1 / 34,5 | 893,2 / 893,1 / 892,8 |
| **25/12, có 3,3 kΩ đúng chỗ** | **0 / 0 / 0** | **1,3 / 1,3 / 1,3** | **891,2** |

- **Nguyên nhân:** sườn lên của ALERT chậm vì điện trở kéo lên bên trong ESP32 yếu, sinh cạnh thừa.
- **Sửa:** thêm 3,3 kΩ từ GPIO27 lên 3V3 của U1. Giữ cho mọi lần đo sau. Trên sơ đồ mới (26/12) điện trở này là **R7**.
- **Minh chứng:** `Buoc 3/phim2_*.txt`, ảnh `anh_mach_3k3_dung_1_2512.png`, `anh_mach_3k3_dung_2_2512.png`.

### 7. Lượt thử điện trở cắm sai (25/12)
- **Kết quả sai:** khoảng ngắn vẫn 18 / 22 / 20, tưởng điện trở không có tác dụng.
- **Nguyên nhân:** điện trở cắm sai phía rãnh, chưa nối vào ALERT.
- **Cách phát hiện:** chụp ảnh mạch, tháo ra đo lại, rồi cắm đúng và đo lần nữa.
- **Minh chứng:** `phim2_co_3k3_2512_233522.txt`, `anh_mach_3k3_sai_vi_tri_2512.png`.

### 8. Sai tốc độ cổng nối tiếp (26/12)
- **Kết quả sai:** lượt `20261226_000338` trống, không có dòng nào từ Logger. Gateway v1.0 cũng bị.
- **Nguyên nhân:** `sdkconfig.defaults` thiếu `CONFIG_ESP_CONSOLE_UART_CUSTOM=y`, nên ESP-IDF bỏ qua số 921600 và dùng 115200.
- **Sửa:** thêm dòng đó. Lượt `20261226_001300` ghi bình thường, bài C2 và G3 đạt.
- **Minh chứng:** ảnh `C2_logger_2612_000507.png` (sai) và `C2_logger_2612_001420.png` (đúng).

### 9. B6: Logger đứng sau một lần lỗi I2C (26/12)
- **Kết quả sai:** lượt `20261226_001857` ngừng ra mẫu ở giây 32,1, không tự phục hồi trong hơn 85 s; `drop` chỉ bằng 1.
- **Nguyên nhân (đọc từ code):** đọc lỗi nên cờ ALERT không được xóa, không có cạnh mới, task lấy mẫu chờ mãi.
- **Sửa:** chờ tối đa 20 ms; quá hạn thì cấu hình lại INA226, xóa cờ, tăng `drop`. Đã build được.
- **Chờ đo lại.** Kết quả đo lại: ____________

### 10. F1: không thấy xung marker (26/12)
- **Kết quả sai:** lượt `20261226_004712` và lần xem trực tiếp cùng ngày đều có 0 cạnh S0, S1.
- **Nguyên nhân:** GND của U3 và U1 chưa thông. Nhóm nghi ray GND của breadboard bị đứt đoạn, chưa đo xác nhận.
- **Sửa:** nối dây thẳng GND của U3 với GND của U1. Lượt `20261226_011124` có 60 xung S0 và 6 xung S1 trong 120 s, bài đạt.

### 11. C6, C7: thiếu 16 mẫu (26/12)
- **Kết quả sai:** lượt 30 phút `20261226_012055` thiếu 16 mẫu trong file, dù U1 báo `drop = 0`.
- **Nguyên nhân:** mất dữ liệu trên đường USB về laptop. Lượt C2 `20261226_030601_C2` cũng thiếu 10 mẫu.
- **Kết quả sau:** lần 2, chung với lượt C0, đủ 1 619 793 mẫu, đạt.
- **Sửa thêm:** tăng bộ đệm nhận từ 4 KB lên 1 MB. Chưa chắc hết hẳn, chờ theo dõi ở các lượt chính.

### 12. H2: script ra sai số 212 s (26/12)
- **Kết quả sai:** script gốc báo hai đồng hồ lệch 212 s.
- **Nguyên nhân:** lúc U3 khởi động có khoảng 0,6 s xung nhiễu trên S0, script ghép nhầm các xung này với lần gửi thật.
- **Hậu quả nếu không sửa:** cửa sổ 30 phút bị đặt sai chỗ, năng lượng tính sai.
- **Sửa:** script tự tìm và bỏ các xung nhiễu ở đầu. Kiểm thử trên dữ liệu giả lập đạt.
- **Số nhóm tính tay sau khi bỏ nhiễu:** C0 là 36 µs. Kết quả script mới trên log thật: ____________

### 13. G1, G2: đếm thiếu 2 gói (26/12)
- **Kết quả sai:** script báo 357 gói và `khop = false`, trong khi U4 đếm 359.
- **Nguyên nhân:** mất 2 dòng (seq 254, 255) trên USB, không phải mất gói Wi-Fi.
- **Sửa:** gói nào U3 đã nhận ACK thì được tính là U4 đã nhận. Kết quả script mới trên log thật: ____________

### 14. H2, C3: đồng hồ U3 kém đều ở C2 (26/12)

| | C0 | C2 | Yêu cầu |
|---|---|---|---|
| Sai số đồng bộ lớn nhất | 36 µs | **12,1 ms** | dưới 1122 µs |
| Lệch sau 30 phút | 0,013 s | **1,07 s** | dưới 1 s |

- **Nguyên nhân:** theo tài liệu ESP-IDF, khi light-sleep `esp_timer` được tính tiếp bằng bộ đếm RTC, kém chính xác hơn thạch anh chính. Nhóm chưa làm thí nghiệm riêng để kiểm chứng.
- **Ảnh hưởng tới năng lượng:** rất nhỏ. Các pha chia theo dây S0, S1 do U1 ghi, đồng bộ chỉ dùng tìm hai đầu cửa sổ 30 phút.
- **Xử lý:** ghi là giới hạn của phép đo.

## 3. Giới hạn cần nói rõ trong báo cáo

- Hai lượt 30 phút ngày 26/12 (`20261226_021235_C0`, `20261226_030601_C2`) đo **hở tải**. Chỉ dùng cho bài về lấy mẫu, mạng và đồng bộ, **không dùng cho năng lượng**.
- E1, E2 mới đo hở tải, một lần.
- C3 mới so với U3, chưa so với đồng hồ máy tính.
- Mã nguồn sửa ngày 26/12 nằm ở nhánh `feature/tuan16-ket-qua-do`, chưa chạy lại trên mạch thật.
- Báo cáo ghi các lỗi này ở Tuần 16, Bảng 16.7.

## 4. Mẫu ghi lỗi mới

```
### <số>. <Bài>: <sai gì> (<ngày>)
- Kết quả sai: <số đo, tên thư mục hoặc file log>
- Nguyên nhân: <đã xác nhận hay mới nghi>
- Sửa: <đã làm gì>
- Đo lại: <số mới, đạt hay không, tên file>
```
