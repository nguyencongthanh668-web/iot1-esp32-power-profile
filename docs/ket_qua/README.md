# Kết quả đo, xếp theo ngày đo (Tuần 16 và 17, từ 24/12/2026)

| Thư mục | Đo gì |
|---|---|
| `24-12` | Phím 1, 2, 5 đến 9, 0 của firmware test; gói lỗi; light-sleep |
| `25-12` | Phím 2 trước và sau khi có R7 3,3 kΩ; phím 3 và 4 |
| `26-12` | C2 (cấu hình 0x4325), B6, F1, G3, C6/C7, hai lượt 30 phút C0 và C2 |
| `27-12_kiem_thu_PC` | Ảnh chạy lại các ca I1 đến I7 và ca 60 giây trên PC, dữ liệu giả lập |
| `28-12` | Phím 1 đến 9, b, 0 của `test_khong_dung`; hiệu chuẩn và các lượt thử trong `hieu_chuan_va_thu` |
| `29-12` | Dòng nền H1, ba lượt chính 30 phút C0, C1, C2, tải xung D6, D7; `kiem_thu_PC` là ảnh kiểm thử script đã sửa |
| `31-12_02-01` | Đo lại I_EN, năm lượt H4, G4 với DUT v1.2, các lượt hỏng, ảnh mạch |

Bốn số đầu trong tên file là ngày đo, ví dụ `2512` là ngày 25/12.

- Các lượt đo từ 24/12 đến 26/12 đều **hở tải**, không dùng để tính năng lượng.
- File `phim2_co_3k3_2512_233522` là lượt **cắm sai** điện trở, giữ lại làm minh chứng.
- Các lần đo sai và cách sửa: `docs/NHAT_KY_LOI_VA_SUA.md`.
- Log thô `logger.csv`, `gateway.csv` của các lượt `20261226_...` nằm trên máy đo, chưa đưa lên đây.

## Ba lượt chính ngày 29/12

| Cấu hình | Thư mục | Dòng (mA) | Năng lượng (J) | mJ mỗi bản tin | Nhận |
|---|---|---|---|---|---|
| C0 | `20261229_095936_C0` | 98,41 | 578,5 | 1611 | 359/359 |
| C1 | `20261229_121254_C1` | 28,65 | 168,4 | 469 | 359/359 |
| C2 | `20261229_112727_C2` | 9,79 | 57,46 | 160 | 359/359 |

- Các lượt lặp lại nằm ở `31-12_02-01`, xem bảng cuối file.
- Log thô của ba lượt này nén trong `logger.zip`. Giải nén ra `logger.csv` ngay trong thư mục đó trước khi chạy script.
- `summary.json` là kết quả của script đã sửa, `summary_truoc_29-12.json` là kết quả của script cũ.
- Các lượt hỏng vẫn giữ lại, lý do nằm trong `docs/NHAT_KY_LOI_VA_SUA.md`.

## Tải xung ngày 29/12

| Bài | Thư mục | Lệch chưa trừ nền | Lệch đã trừ nền | Yêu cầu |
|---|---|---|---|---|
| D6, xung 10 % | `20261229_141443` | 3,54 % | 3,12 % | không quá 5 % |
| D7, xung 1 % | `20261229_141821` | 6,33 % | 2,12 % | không quá 5 % |
| D7 lặp lại, chỉ đối chiếu | `20261229_142327` | 6,47 % | 2,26 % | |

- Nền đo riêng lúc tải tắt: `20261229_142213`, 0,0357 mA.
- Tính lại: `python phan_tich_nang_luong.py <luot> --tai-xung --nen <luot_nen>`.
- Các lượt `125907`, `130236`, `131039`, `132559`, `133057` không có dòng tải vì MOSFET không dẫn.

## Bốn cách gửi ở chế độ C2, tối 29/12

| Lượt | Thư mục | Gom tin | DTIM | mJ mỗi bản tin | So với T1 |
|---|---|---|---|---|---|
| T1 | `20261229_173851_C2` | không | 1 | 168,4 | mốc |
| T2 | `20261229_182509_C2` | 6 | 1 | 150,0 | giảm 10,9 % |
| T4 | `20261229_201705_C2` | không | 10 | 65,4 | giảm 61,2 % |
| T3 | `20261229_192312_C2` | 6 | 10 | 46,7 | giảm 72,2 % |

Mỗi lượt 30 phút, nhận 359/359. Mỗi cách mới đo một lượt.

## G4, thời gian kết nối lại, tối 29/12

| Cấu hình | Thư mục | Nối lại được | Từ lúc tắt U4 tới lúc có IP (trung vị) |
|---|---|---|---|
| C2 | `20261229_211604_C2` | 10/10 | 12,0 s |
| C1 | `20261229_213304_C1` | 15/15 | 12,0 s |
| C0 lượt 1 | `20261229_214817_C0` | 10/15 | 11,9 s |
| C0 lượt 2 | `20261229_221116_C0` | 6/14 | 12,1 s |

G4 ở C0 với v1.0 **không đạt**. Đo lại với v1.2 ngày 02/01 thì đạt, xem bảng cuối file. Lý do và cách sửa ở mục 38 của `docs/NHAT_KY_LOI_VA_SUA.md`. `anh_toi` là ảnh màn hình và đồ thị, `nhac_g4.py` là công cụ nhắc giờ bấm nút.

## Đo lại từ 31/12/2026 đến 02/01/2027

| Cấu hình | Thư mục | Dòng (mA) | mJ mỗi bản tin | Nhận |
|---|---|---|---|---|
| C0 | `20270101_212544_C0` | 99,42 | 1630 | 359/359 |
| C0 | `20270102_183632_C0` | 99,24 | 1628 | 359/359 |
| C1 | `20270101_224343_C1` | 28,75 | 472 | 359/359 |
| C1 | `20270102_192138_C1` | 28,74 | 473 | 359/359 |
| C2 | `20270101_233728_C2` | 8,79 | 144 | 359/359 |

- Cộng với các lượt ngày 29/12 (T1 tính là lượt C2 thứ hai) thì mỗi cấu hình có ba lượt. Trung bình: C0 99,03, C1 28,71, C2 9,61 mA. Chênh lớn nhất: 1,0 %, 0,35 %, 15 %.
- G4 ở C0 với DUT v1.2: `20270102_163249_C0` 15/15, `20270102_164810_C0` 15/15. U3 cấp điện qua USB nên không dùng để tính năng lượng.
- I_EN: `20261231_123949` (995 Ω) và `20261231_124503` (329,2 Ω).
- Các thư mục còn lại là nền, lượt thử hoặc lượt hỏng. Lý do ở mục 40 đến 48 của `docs/NHAT_KY_LOI_VA_SUA.md`.
- `logger.csv` nén trong `logger.zip`, giải nén ngay trong thư mục đó trước khi chạy script.
