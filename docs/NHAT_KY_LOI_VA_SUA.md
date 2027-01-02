# Nhật ký các lần đo sai và cách sửa, đề tài IoT-1

Dùng khi viết báo cáo. **Mọi lần đo sai, đo hỏng, đoán sai và lần sửa đều phải có trong báo cáo**, không chỉ kết quả cuối. Cập nhật lần cuối: 02/01/2027, theo sổ kết quả và log trong `ketqua 29-12`, `ketqua 02-01`.

Trạng thái: **Đã xác nhận** = đo lại thấy hết lỗi. **Đã sửa, chờ đo** = đã sửa nhưng chưa thử trên mạch thật. **Chưa sửa** = vẫn còn.

## 1. Bảng tóm tắt

| # | Ngày | Bài | Sai thế nào | Trạng thái |
|---|---|---|---|---|
| 1 | 22/12 | I5 | Script không phát hiện 225 mẫu mất khi số thứ tự vẫn liền | Đã xác nhận 29/12, xem mục 27 |
| 2 | 24/12 | (lắp mạch) | INA226 mất kết nối vì dây cắm khác phía rãnh breadboard | Đã xác nhận |
| 3 | 24/12 | (build) | Hướng dẫn thiếu lệnh tải `firmware/components`, build báo lỗi | Đã xác nhận |
| 4 | 24/12 | E3 | Lần 1 đếm nút ra 18 thay vì 20 | Lần 2 đúng 20; nguyên nhân lần 1 chưa rõ |
| 5 | 24/12 | E6 | Dự đoán sai: `vTaskDelay` không trôi | Ghi theo số đo |
| 6 | 24–25/12 | C1, C4 | Xung ALERT thừa, độ rung lớn | Đã xác nhận |
| 7 | 25/12 | C1 | Lượt thử điện trở đầu tiên không có tác dụng vì cắm sai | Đã xác nhận |
| 8 | 26/12 | C2, G3 | Cổng chạy 115200 thay vì 921600, log trống | Đã xác nhận |
| 9 | 26/12 | B6 | Logger đứng hẳn sau khi rút SDA | Đã xác nhận 28/12 |
| 10 | 26/12 | F1 | Không thấy xung S0, S1 nào | Đã xác nhận |
| 11 | 26/12 | C6, C7 | Lần 1 thiếu 16 mẫu | Lần 2 đạt. Ba lượt 29/12 vẫn mất vài mẫu, xem mục 30 |
| 12 | 26/12 | H2 | Script ra sai số 212 s | Đã xác nhận 28/12 |
| 13 | 26/12 | G1, G2 | Đếm 357 thay vì 359 gói | Đã xác nhận 28/12 |
| 14 | 26/12 | H2, C3 | Đồng hồ U3 kém đều khi chạy C2 | Đã xác nhận 29/12, xem mục 28 |
| 15 | 28/12 | E1, E2 | Lượt 33 Ω đầu tiên chỉ có khoảng 6 mA, nhiễu 8 mA | Lần 2 được 97 mA |
| 16 | 28/12 | A2, A3 | Tiếp xúc dây nguồn kém, IN+ đến IN− chênh 53 mV | Chỉnh dây còn 9,8 mV |
| 17 | 28/12 | D1 | Mạch bị chập lúc đo, dòng khoảng 462 mA | Lượt sau đạt |
| 18 | 28/12 | D3 và các bài trước đó | Chân âm tụ C1 bị hở | Đã xác nhận 28/12, σ giảm từ 0,1741 xuống 0,0212 mA |
| 19 | 28/12 | D2, D3 | INA226 đọc cao hơn dòng thật 13 đến 14 % | Đã xác nhận 28/12: k = 1,157, đã hiệu chuẩn |
| 20 | 28/12 | A1, E1 | Đường 3,3 V lên khoảng 5 V | Đã xác nhận |
| 21 | 28/12 | A2 | Hao áp trên dây GND và dây nguồn | Đã xác nhận |
| 22 | 28/12 | D3, D4 | Thang mA của đồng hồ không dẫn | Đã tránh, đồng hồ chưa sửa |
| 23 | 28/12 | Phím b | Dự đoán sai về "chỉ timer" | Ghi theo số đo |
| 24 | 28/12 | Phím 0 | Lần đầu đếm được 0 | Lần 2 đếm 10 |
| 25 | 29/12 | H1 | Ba lượt nền hỏng | Đã xác nhận |
| 26 | 29/12 | C0 | U3 tự khởi động lại mỗi 0,44 s | Xuất hiện lại từ 31/12, xem mục 40 |
| 27 | 22/12, 29/12 | I5 | Script không thấy mẫu mất | Đã xác nhận 29/12 |
| 28 | 26–29/12 | H2 | Đồng bộ kém ở C2 | Đã xác nhận 29/12 |
| 29 | 29/12 | D6, D7 | MOSFET không dẫn | Đã xác nhận, đo lại đạt |
| 30 | 29/12 | C0, C1, C2 | Mất 8, 10, 33 mẫu trên USB | Còn tồn tại, không đáng kể |
| 31 | 29/12 | C0 | Năng lượng có thể cao hơn thật khoảng 3 % | Còn tồn tại, ghi là giới hạn |
| 32 | 29/12 | D7 | Lệch 6,33 %, quá mức 5 % vì chưa trừ nền | Đã xác nhận |
| 33 | 29/12 | D7 lặp lại | Khoảng trống 22 ms, `drop` = 1 | Chưa rõ nguyên nhân, chỉ dùng đối chiếu |
| 34 | 29/12 | T1 đến T4 | GND của U4 hở với mạch | Đã xác nhận |
| 35 | 29/12 | H2 ở T3, T4 | Sai số đồng bộ 1776 và 1717 µs khi DTIM 10 | Còn tồn tại, ghi là giới hạn |
| 36 | 29/12 | T4 | Khoảng trống 22 ms, mất 19 mẫu | Chưa rõ nguyên nhân, giống mục 33 |
| 37 | 29/12 | T3, G4 | Ba lượt dừng sớm | Đã đo lại |
| 38 | 29/12 | G4 | Ở C0, U3 không biết đã mất mạng | Đạt với v1.2 (02/01), đoạn code mới chưa thử riêng |
| 39 | 29/12 | T1 đến T4 | Dự kiến thấp hơn số đo 5 đến 10 mJ | Ghi theo số đo |
| 40 | 31/12–02/01 | C0, C2, G4 | U3 khởi động lại mỗi 0,44 s vì tiếp xúc kém trên đường 3,3 V | Đã sửa, hai lượt sau đạt |
| 41 | 01/01 | C0 | U3 đứng yên ở khoảng 50 mA | Đã hết, nguyên nhân chưa xác nhận |
| 42 | 01/01 | Nền C0 | Nền ra 90 mA | Đã đo lại, nguyên nhân chưa xác định |
| 43 | 01/01 | Nền C1 | 3,3 V chập GND do cắm nhầm dây | Đã xác nhận |
| 44 | 31/12, 01/01 | Nền | U1 tự khởi động lại giữa lúc ghi | Còn tồn tại |
| 45 | 31/12 | R6, nền | Các lượt thử sai dây hoặc không có điện | Đã đo lại |
| 46 | 02/01 | G4 | U3 không chạy với sạc dự phòng | Đã tránh |
| 47 | 01–02/01 | H4 | RSSI chênh tới 37 dB giữa các lượt | Còn tồn tại |
| 48 | 29/12, 01/01 | C2 | Ba lượt chênh 15 % | Còn tồn tại, chưa rõ nguyên nhân |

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
- **Đo lại 28/12** (`20261228_014049`): đạt. SDA hở khoảng 9,45 s, mất 8422 mẫu trong lúc hở, sau đó Logger tự ghi tiếp 8913 mẫu mỗi 10 s. `drop` = 450, khớp với một lần thử lại mỗi khoảng 21 ms.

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
- **Số nhóm tính tay sau khi bỏ nhiễu:** C0 là 36 µs. Kết quả script mới trên log thật (28/12): C0 35,6 µs, C2 12 054 µs.

### 13. G1, G2: đếm thiếu 2 gói (26/12)
- **Kết quả sai:** script báo 357 gói và `khop = false`, trong khi U4 đếm 359.
- **Nguyên nhân:** mất 2 dòng (seq 254, 255) trên USB, không phải mất gói Wi-Fi.
- **Sửa:** gói nào U3 đã nhận ACK thì được tính là U4 đã nhận. Kết quả script mới trên log thật (28/12): 359 và 359, `khop = true`, cho cả C0 và C2.

### 14. H2, C3: đồng hồ U3 kém đều ở C2 (26/12)

| | C0 | C2 | Yêu cầu |
|---|---|---|---|
| Sai số đồng bộ lớn nhất | 36 µs | **12,1 ms** | dưới 1122 µs |
| Lệch sau 30 phút | 0,013 s | **1,07 s** | dưới 1 s |

- **Nguyên nhân:** theo tài liệu ESP-IDF, khi light-sleep `esp_timer` được tính tiếp bằng bộ đếm RTC, kém chính xác hơn thạch anh chính. Nhóm chưa làm thí nghiệm riêng để kiểm chứng.
- **Ảnh hưởng tới năng lượng:** rất nhỏ. Các pha chia theo dây S0, S1 do U1 ghi, đồng bộ chỉ dùng tìm hai đầu cửa sổ 30 phút.
- **Xử lý:** lúc đó ghi H2 là Không đạt vì lượt C2 vượt 1 chu kỳ mẫu. Đã sửa ngày 29/12, xem mục 28.

### 15. E1, E2: tải 33 Ω chưa có điện (28/12)
- **Kết quả sai:** `phim34_33ohm_2812_011441.txt` ra khoảng 5,9 mA, σ = 8 mA ở chu kỳ 1122 µs. Tải 33 Ω phải ra khoảng 85 đến 100 mA.
- **Nguyên nhân:** người đo ghi là tải chưa được cấp điện đúng.
- **Đo lại:** `phim34_33ohm_lan2_2812_013137.txt` ra 97,1 mA, σ = 0,139 mA. Mức nhanh nhất còn đủ mẫu vẫn là 588 µs. Dòng 588 µs trong log bị hỏng ký tự ở đầu.

### 16. A2, A3: tiếp xúc dây nguồn kém (28/12)
- **Kết quả sai:** IN+ = 3,132 V, IN− = 3,079 V, chênh 53 mV.
- **Sửa:** ấn chặt và chỉnh dây. Đo lại IN+ = 3,19 V, chênh 9,8 mV. Sau 5 phút IN+ = 3,178 V, trôi 0,38 %.

### 17. D1: mạch bị chập (28/12)
- **Kết quả sai:** lượt `20261228_015457` có dòng khoảng 462 mA khi đáng ra hở tải.
- **Đo lại:** `20261228_020801` ra 0,0061 mA, đạt. Sổ chưa ghi chỗ bị chập.

### 18. Chân âm tụ C1 bị hở (28/12)
- **Kết quả sai:** hai lượt D3 `20261228_021711` và `20261228_023126` có σ = 0,10 đến 0,12 mA, điện áp chỉ 3,19 V.
- **Nguyên nhân:** đo từ chân âm C1 xuống GND ra 39 MΩ, tức là hở mạch.
- **Sửa:** nối lại C1. Lượt `20261228_024814` có σ = 0,021 mA, điện áp 3,266 V.
- **Ảnh hưởng:** A1, A2, A3, D2, E1, E2 đo lúc C1 còn hở, cần đo lại nhanh.

### 19. D2, D3: INA226 đọc cao hơn 13 đến 14 % (28/12)

| Tải | Dòng thật (V ÷ R) | INA226 | Tỷ số sau khi trừ điểm 0 |
|---|---|---|---|
| 3,3 kΩ | 0,991 mA | 1,1257 mA | 1,130 |
| 330 Ω | 9,921 mA | 11,3078 mA | 1,139 |

- **Nhận xét:** sai theo tỷ lệ gần như cố định, k tạm tính 1,140. Ở 97 mA, đồng hồ đo giữa IN+ và IN− được 9,8 mV, INA226 đọc tương đương 9,71 mV. Vì vậy INA226 đọc điện áp đúng, nghi điện trở shunt thật khoảng 0,114 Ω.
- **Đã xác nhận** ngày 28/12 bằng D4, xem mục 22.

### 20. A1, E1: đường 3,3 V lên khoảng 5 V (28/12)
- **Kết quả sai:** đo được 4,94 đến 5,16 V tại IN+. Bỏ lượt `phim34_33ohm_C1ok_2812_163951`.
- **Nguyên nhân:** đầu dây nguồn trên HW-131 cắm nghiêng, sát chân 5V.
- **Sửa:** cắm lại vào chân 3.3V. Đo lại 3,293 V. Từ đó phải đo điện áp trước khi nối U3.

### 21. A2: hao áp trên dây (28/12)
- **Kết quả sai:** dây GND của INA226 có điện trở 8,8 Ω; IN+ có tải chỉ 3,167 V.
- **Sửa:** cắm thêm một dây GND (còn 0,6 Ω) và một dây nguồn song song (IN+ lên 3,217 V).

### 22. D3, D4: đồng hồ thang mA không dẫn (28/12)
- **Kết quả sai:** mắc nối tiếp thì dòng bằng 0, lượt `20261228_174314`.
- **Nguyên nhân:** nghi đứt cầu chì đường mA, chưa mở ra kiểm tra.
- **Tránh:** tính dòng bằng điện áp trên điện trở chia điện trở. D2, D3, D4 lệch 1,46 %, 0,57 %, 0,01 %. k = 1,15686, tức shunt thật khoảng 0,116 Ω (xác nhận nghi ngờ ở mục 19).

### 23. Phím b: dự đoán sai về "chỉ timer" (28/12)
- **Dự đoán:** gần như không mất mẫu, đọc trùng khoảng 2 %.
- **Đo được:** mất 3,5 đến 3,7 %, trùng khoảng 200 lần trong 4 giây.
- **Giải thích (chưa làm thí nghiệm riêng):** mẫu mới tới giữa lệnh đọc 0x01 và 0x06, lệnh 0x06 xóa luôn cờ của mẫu chưa kịp lấy.

### 24. Phím 0: lần đầu đếm được 0 (28/12)
- **Kết quả sai:** `khong_dung_nut_2812_161628` đếm 0 ở cả hai cách. Sổ không ghi lý do.
- **Đo lại:** `khong_dung_nut_2812_162237` đếm 10 và 10. Nút không rung nên bài này không chứng minh được tác dụng của chống rung.

### 25. H1: ba lượt nền hỏng (29/12)
- `20261229_084226`: không có dữ liệu, không mở được cổng COM.
- `20261229_094455`: ra 103 mA thay vì khoảng 6 mA, vì chưa cắm 1 kΩ từ EN xuống GND nên U3 vẫn chạy.
- `20261229_111708`: không có số đo dòng, vì số cổng COM đổi sau khi cắm lại, ghi nhầm cổng của U4.
- **Sửa:** chạy `do_iot1.py tim` trước mỗi lượt, nhìn IN+ và dòng nền trước khi chạy lượt chính.

### 26. C0: U3 tự khởi động lại mỗi 0,44 s (29/12)
- **Kết quả sai:** `20261229_091619_C0` và `20261229_095446_C0`, Gateway nhận 0 bản tin, S0 và S1 đầy xung nhiễu.
- **Nguyên nhân:** nghi sụt áp lúc bật Wi-Fi, **chưa xác nhận**. Cả hai lượt đều bật U3 bằng cách rút 1 kΩ khỏi EN khi đang có điện.
- **Sửa:** tắt HW-131, rút 1 kΩ, chạy lệnh ghi, rồi mới bật HW-131. Ba lượt sau đều nhận 359/359.

### 27. I5: script không thấy mẫu mất (22/12, sửa 29/12)
- **Kết quả sai:** bỏ 225 mẫu và đánh lại số thứ tự thì `quality()` báo mất 0, `ok = True`.
- **Code cũ (`iot1lib.py`):**
  ```python
  missing = int(np.sum(d_idx[d_idx > 1] - 1))
  q["ok"] = bool(missing == 0 and q["khoang_mau_max_us"] <= max_gap_us and q["drop_logger"] == 0
                 and np.all(d_t > 0))
  ```
- **Sai ở chỗ:** chỉ nhìn số thứ tự và ngưỡng 10 ms. Khoảng cách ở chỗ mất chỉ 2,253 ms nên không bị báo.
- **Sửa:** thêm hàm `mat_theo_thoi_gian`, chia từng khoảng cho chu kỳ mẫu, và thêm điều kiện `mat_dt == 0`. Báo đúng 225.

### 28. H2: đồng bộ kém ở C2 (26/12 và 29/12, sửa 29/12)
- **Kết quả sai:** sai số lớn nhất 12 054 µs (lượt 26/12) và 4234 µs (lượt 29/12), yêu cầu dưới 1122 µs.
- **Code cũ (`fit_sync`):**
  ```python
  a, b = np.polyfit(x[fit], y[fit], 1)
  res = y[chk] - (a * x[chk] + b)
  ```
- **Sai ở chỗ:** một đường thẳng cho cả 30 phút, trong khi đồng hồ U3 chạy không đều lúc ngủ.
- **Sửa:** nội suy theo từng đoạn giữa hai cạnh S0 (`noi_suy_dong_ho`). Khớp bằng cạnh chẵn, kiểm tra trên cạnh lẻ. Còn 490 µs và 498 µs, đạt. Năng lượng không đổi.

### 29. D6, D7: MOSFET không dẫn (29/12)
- **Kết quả sai:** `20261229_125907`, `130236`, `132559`: dòng gần 0, lệch 99,5 % và 95,3 %.
- **Nguyên nhân:** chân 1 và 3 bị hở, chân 2 và 3 đấu ngược; sửa xong vẫn không dẫn vì mối hàn chân 2 (S) bị hở.
- **Sửa:** hàn lại chân 2, từ chấm hàn tới chân chip còn 0 Ω. R6 có xung khoảng 87 mA.
- **Đo lại:** D6 lệch 3,12 % (`20261229_141443`), D7 lệch 2,12 % (`20261229_141821`), cả hai đạt. Hai số này đã trừ nền, xem mục 32.

### 30. Ba lượt chính mất vài mẫu trên USB (29/12)
- C0 mất 8, C1 mất 10, C2 mất 33 mẫu; C1 và C2 có dòng bị ghi lặp. Logger báo `drop = 0`.
- **Xử lý:** giữ kết quả, ghi chú. Nhiều nhất 0,002 % số mẫu.

### 31. Năng lượng C0 có thể cao hơn thật khoảng 3 % (29/12)
- **Nguyên nhân:** V0 đo lúc U3 tắt (3,276 V), khi U3 chạy IN+ chỉ còn 3,18 V.
- **Xử lý:** chưa sửa số chính thức, ghi là giới hạn. Tính thử với hao áp trên dây: 560 đến 562 J thay vì 578,5 J.

### 32. D7: lệch 6,33 % vì chưa trừ nền (29/12)
- **Kết quả sai:** D7 (`20261229_141821`) lệch 6,33 %, quá mức 5 %. D6 lệch 3,54 %.
- **Nguyên nhân:** khi tải tắt, số đọc sau hiệu chuẩn vẫn là 0,0357 mA, vì đường hiệu chuẩn không đi đúng qua điểm 0. Phần dư bằng khoảng 4 % dòng trung bình 0,9 mA của D7.
- **Code cũ (`phan_tich_nang_luong.py`):**
  ```python
  p = (meta.get("v0_v", 3.3) - i_tot * meta.get("r_shunt_ohm", 0.1)) * i_tot
  ```
- **Sửa:** đo nền riêng 1 phút lúc tải tắt (`20261229_142213`), thêm tùy chọn `--nen` để trừ trước khi tính. D7 còn 2,12 %, D6 còn 3,12 %.
- **Ba lượt C0, C1, C2 không bị ảnh hưởng**, vì đã trừ dòng nền đo bằng cùng hệ.
- **Còn lại:** cả hai bài lệch về phía cao. Mức 1 % thật là 0,989 %, tính theo số này D7 lệch 3,28 %. Khoảng 1,7 đến 1,9 % do E đo lấy 3,16 V tại IN+, E tính lấy 3,10 V trên R6. Khoảng 1,5 % còn lại chưa tách được nguyên nhân.

### 33. D7 lặp lại có khoảng trống 22 ms (29/12)
- **Kết quả:** `20261229_142327` có `drop` = 1, mất khoảng 21 mẫu. Sai lệch năng lượng vẫn là 2,26 %.
- **Nguyên nhân:** chưa rõ. Khoảng trống dài hơn một chút so với thời gian chờ 20 ms của Logger, nên có thể là một lần tự phục hồi, đây chỉ là phỏng đoán.
- **Xử lý:** chỉ dùng để đối chiếu.

### 34. GND của U4 hở với mạch (29/12)
- **Hiện tượng:** đo được khoảng 8 MΩ giữa GND của U4 và GND của mạch. Trước đó hai bên chỉ thông nhau qua cáp USB vào laptop.
- **Sửa:** nối lại dây GND trước khi đo T1. Ở T1 đến T4 số xung GW_RX khớp số gói.

### 35. H2: đồng bộ vượt mức khi DTIM 10 (29/12)
- **Kết quả:** T3 1776 µs, T4 1717 µs, yêu cầu dưới 1122 µs. T1 và T2 đạt (527 và 515 µs).
- **Nguyên nhân (suy luận):** U3 ngủ lâu hơn nên đồng hồ lệch nhiều hơn giữa hai xung S0.
- **Ảnh hưởng:** năng lượng gần như không đổi vì cửa sổ dài 30 phút và các pha chia theo S0, S1 do U1 ghi.

### 36. T4: khoảng trống 22 ms (29/12)
- `20261229_201705_C2` có `drop` = 1, mất 19 trên 1,63 triệu mẫu. Giống mục 33, chưa rõ nguyên nhân. Giữ kết quả.

### 37. Ba lượt dừng sớm (29/12)
- `20261229_192233_C2` và `20261229_214751_C0` dừng sau 7 s, `20261229_211154_C2` dừng sau 231 s. Đã chạy lại, không dùng ba lượt này.

### 38. G4: ở C0, U3 không biết đã mất mạng (29/12)
- **Kết quả sai:** ba đoạn dài khoảng 150 đến 180 s không có ACK. Lượt `20261229_214817_C0`: giây 227 đến 407. Lượt `20261229_221116_C0`: giây 154 đến 303 và 364 đến 538. U3 nhận ra 10/15 và 6/14 lần tắt U4. C1 (15/15) và C2 (10/10) không gặp.
- **Nguyên nhân:** **chưa xác nhận.** Cả ba đoạn bắt đầu ở một lần giữ EN ngắn hoặc bị nhả giữa chừng, nên nghi U4 phát sóng lại trước khi U3 kết luận mất mạng. Nhưng sau đó có 5 lần giữ đủ 10 s mà U3 vẫn không nhận ra.
- **Code cũ (DUT v1.0):**
  ```c
  log_ev(acked ? EV_ACK_RX : EV_TIMEOUT, seq);
  ```
- **Sai ở chỗ:** chỉ ghi lại là không có ACK. Việc nối lại phụ thuộc hoàn toàn vào sự kiện mất mạng của Wi-Fi.
- **Sửa (DUT v1.2):** 3 gói liên tiếp không có ACK thì gọi `esp_wifi_disconnect()` để tự nối lại. Đã biên dịch được, **chưa đo**.
- **Cách đếm số lần tắt U4:** lúc U4 bị giữ EN, chân GW_RX thả nổi nên U1 ghi được nhiễu. `t_rc_s` của script tính cả các lần mất kết nối do mở cổng COM, nên nhiều hơn số lần giữ nút.

### 39. Dự kiến của T2, T3, T4 thấp hơn số đo (29/12)
- **Dự kiến:** 140, 40, 60 mJ. **Đo được:** 150,0, 46,7, 65,4 mJ.
- **Một phần lý do:** DTIM 10 đo được 2,1 lần thức mỗi giây thay vì 1. Chưa tìm được vì sao có lần thức thêm.

### 40. U3 tự khởi động lại mỗi 0,44 s (29/12, 31/12 đến 02/01)
- **Kết quả sai:** `20261231_135001_C0`, `20261231_135035_C0` (tốt 14,5 phút rồi lỗi), `20270101_210713_C0`, `20270101_233502_C2`, `20270102_155557_C0`, `20270102_172628_C0`. Cùng kiểu với hai lượt C0 đầu ngày 29/12 (lỗi lúc đó chỉ né bằng cách đổi thứ tự bật nguồn).
- **Đo được:** 01/01 dây JP1 sụt 0,14 đến 0,17 V, chân 3V3 của U3 còn 2,8 V. 02/01 IN− 3,218 V nhưng tại U3 chỉ 3,076 V.
- **Nguyên nhân:** tiếp xúc kém trên đường 3,3 V (JP1, dây HW-131 tới IN+, chân 3V3 của U3). Việc mạch bảo vệ sụt áp của chip ra lệnh khởi động lại là suy luận, chưa đọc mã nguyên nhân khởi động lại.
- **Sửa:** thay JP1, mắc hai dây JP1 và hai dây GND song song, thay dây từ HW-131, ấn chặt U3. Áp tại U3 lên 3,176 V.
- **Đo lại:** `20270102_183632_C0`, `20270102_192138_C1` chạy đủ 30 phút, 359/359.

### 41. U3 đứng yên ở khoảng 50 mA (01/01)
- **Kết quả sai:** `20270101_211956_C0`, U3 không vào Wi-Fi.
- **Nguyên nhân:** nguồn vào U3 bật tắt hai lần trong 15 s đầu, nghi khởi động dở dang, chưa xác nhận.
- **Sửa:** tắt HW-131, chạy lại lệnh ghi, bật nguồn một lần. Đo lại `20270101_212544_C0` đạt.

### 42. Nền C0 ra 90 mA (01/01)
- **Kết quả sai:** `20270101_204625`, `20270101_205258`.
- **Nguyên nhân:** chưa xác định. Nghi dây tạm của R6 còn nối GND hoặc 1 kΩ chưa nối đúng EN.
- **Đo lại:** `20270101_205612`, 6,34 mA.

### 43. Đường 3,3 V chập GND (01/01)
- **Kết quả sai:** `20270101_221010`, `20270101_221228`; IN+ chỉ 46 đến 66 mV.
- **Nguyên nhân:** dây GND cắm nhầm vào chân 3.3V của HW-131 (người đo xác nhận).
- **Sửa:** cắm lại đúng chân, đo thông mạch trước khi bật. Đo lại `20270101_224001`, 6,37 mA.

### 44. U1 tự khởi động lại giữa lúc ghi nền (31/12, 01/01)
- **Kết quả sai:** `20261231_133102` (12 s), `20270101_232050` (5 s).
- **Nguyên nhân:** chưa xác định. Chạy lại lượt nền. **Còn tồn tại.**

### 45. Kiểm tra R6 và nền ngày 31/12
- `20261231_120816`: không có dòng qua R6. `20261231_122858`: 184 mA, S0 và S1 có cạnh, nghi U3 vẫn nối vào mạch. `20261231_131614`: 6,8 mA, nghi còn cắm 330 Ω. `20261231_131915`, `20261231_133330_C0`: mạch hoặc U3 không có điện.
- **Đo lại:** `20261231_123415`, R6 87,27 mA so với 87,14 mA, lệch 0,14 %.

### 46. U3 không chạy khi cắm sạc dự phòng ở bài G4 (02/01)
- **Kết quả sai:** `20270102_161757_C0`, `20270102_162323_C0` là hai lượt chạy thử.
- **Sửa:** cấp điện cho U3 qua USB của máy tính. Vì vậy hai lượt G4 không dùng để tính năng lượng.

### 47. RSSI năm lượt H4 từ −4,9 đến −41,5 dBm (01/01, 02/01)
- **Nguyên nhân:** hai kit và anten bị xê dịch khi sửa dây. Yêu cầu là chênh không quá 3 dB. **Còn tồn tại.**
- C0 và C1 vẫn lặp lại trong 1,0 % và 0,35 %.

### 48. Ba lượt C2 chênh 15 % (29/12, 01/01)
- **Đo được:** 9,79; 10,26; 8,79 mA. Ba lượt đều thức khoảng 17 600 lần, nhưng tổng thời gian thức nghe beacon là 173, 183, 158 s.
- **Nguyên nhân:** chưa biết vì sao có lần thức lâu hơn.
- **Sửa nhận xét cũ:** T2 (150,0 mJ) nằm trong khoảng của ba lượt C2 (144 đến 168 mJ), nên không kết luận được gom tin một mình giảm tổng năng lượng.

### Cập nhật mục 38 (G4)
- 02/01, DUT v1.2, C0: 15/15 và 15/15 lần nối lại (`20270102_163249_C0`, `20270102_164810_C0`). Đoạn dài nhất không có ACK là 20 s và 15 s. G4 chuyển sang **Đạt với v1.2**.
- Trong cả 30 lần, Wi-Fi tự báo mất mạng trước khi đủ 3 gói mất ACK, nên đoạn code mới chưa phải chạy lần nào.

### Đo lại I_EN (31/12)
- Qua 995 Ω: 1,224 V, I_EN = 1,230 mA, nền 5,054 mA. Qua 329,2 Ω: 0,616 V, 1,871 mA, nền 4,922 mA. Lệch 0,132 mA.

## 3. Giới hạn cần nói rõ trong báo cáo

- Hai lượt 30 phút ngày 26/12 (`20261226_021235_C0`, `20261226_030601_C2`) đo **hở tải**. Chỉ dùng cho bài về lấy mẫu, mạng và đồng bộ, **không dùng cho năng lượng**.
- Mỗi chế độ C0, C1, C2 có ba lượt (29/12, 01/01, 02/01). Lượt thứ ba của C2 là T1, chạy firmware v1.1.
- Độ đúng của dòng dựa vào hiệu chuẩn D1 đến D5. Mức 87 mA cũng được dùng để tính k, nên không phải kiểm chứng độc lập. D6, D7 kiểm chứng phần lấy mẫu và cộng dồn năng lượng, nhưng V và R vẫn đo bằng cùng đồng hồ.
- T2, T3, T4 mỗi cách mới đo một lượt. T2 nằm trong khoảng của ba lượt C2.
- Firmware DUT v1.2 đã đo G4 ở C0, 30/30 lần nối lại, nhưng đoạn tự ngắt chưa được thử riêng.
- Mã nguồn sửa ngày 29/12 nằm ở nhánh `feature/tuan17-toi-uu`.
- Báo cáo ghi các lỗi này ở Tuần 16 (Bảng 16.10) và Tuần 17 (Bảng 17.9, 17.18, các mục V đến XII).

## 4. Mẫu ghi lỗi mới

```
### <số>. <Bài>: <sai gì> (<ngày>)
- Kết quả sai: <số đo, tên thư mục hoặc file log>
- Nguyên nhân: <đã xác nhận hay mới nghi>
- Sửa: <đã làm gì>
- Đo lại: <số mới, đạt hay không, tên file>
```
