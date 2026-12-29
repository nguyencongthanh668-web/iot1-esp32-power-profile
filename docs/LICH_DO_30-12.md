# Lịch đo phần bắt buộc còn lại, đề tài IoT-1

Lập ngày 29/12/2026. File này **thay cho** `LICH_DO_28-12_ban2.md`.

Đang có **48 bài đạt, 0 không đạt, 7 chưa xong**. Lịch này chỉ gồm phần cần đo.

| Đo | Không đo |
|---|---|
| **T1 đến T4**: so sánh có gom tin và không gom tin | E4, E9, G5: không bắt buộc |
| **G4**: thời gian kết nối lại | H4 (lặp 3 lượt): lấy T1 làm lượt lặp thứ hai của C2, không đo thêm |
| **D6, D7**: kiểm chứng năng lượng bằng tải xung | |

## 1. Có cần đồng hồ vạn năng không?

**Có, nhưng chỉ dùng thang V và thang Ω.** Không dùng thang mA, vì đường mA của đồng hồ đang không dẫn và lịch này không cần tới.

| Bài | Cần đồng hồ? | Đo gì |
|---|---|---|
| Kiểm tra trước khi đo | **Có** | Đường 3,3 V trước khi nối U3 (ngày 28/12 từng lên 5 V), áp trên R6 |
| T1 đến T4 | **Có**, 4 lần, mỗi lần vài giây | V0 tại IN+ trước mỗi lượt |
| G4 | **Không** | Chỉ đo thời gian |
| D6, D7 | **Có** | Thông mạch MOSFET, R-tai, V-tai, V0 |

Nếu không mượn được đồng hồ, vẫn đo được G4. T1 đến T4 thì phải có, ít nhất để chắc nguồn là 3,3 V trước khi nối U3.

## 2. Lịch

| Ngày | Buổi | Việc | Thời gian ước tính |
|---|---|---|---|
| 29/12 hoặc sáng 30/12 | Ở nhà | Chép code, build sẵn 4 bản | 30 đến 45 phút |
| 30/12 | **A** | Kiểm tra mạch, rồi T1, T2, T3, T4 | khoảng 3 giờ 15 |
| 31/12 | **B** | G4, rồi D6 và D7 | khoảng 2 giờ |
| 01–02/01 | | Điền báo cáo, dự phòng đo lại | |
| 03/01 | | Hạn cuối | |

**Thiếu giờ thì giữ theo thứ tự:** T1, T2 → T4 → T3 → D6, D7 → G4.

T1 và T2 **phải đo cùng một buổi**, vì đây là cặp so sánh trực tiếp.

---

# Ở NHÀ: chép code và build

## 3. Chép code mới

Chép `code_29-12.zip` vào `C:\iot1`. Mở **ESP-IDF PowerShell**:

```powershell
Copy-Item C:\iot1\pc_tools\v1.0 C:\iot1\pc_tools_v1.0_sao_luu -Recurse
Expand-Archive C:\iot1\code_29-12.zip C:\iot1 -Force
cd C:\iot1\pc_tools\v1.0
python tests\test_phan_tich.py
```

Phải ra `Ran 12 tests` và `OK`. Bản này đã gồm phần sửa I5 và H2 của nhóm. `calib.json` và thư mục `data` không bị đụng tới.

**Firmware v1.1 là thư mục mới**, code v1.0 giữ nguyên.

## 4. Build

```powershell
cd C:\iot1\firmware\dut\v1.1_gom_tin
idf.py -B build_1tin -D SDKCONFIG=sdkconfig.1tin -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.c2" build
idf.py -B build_gom6 -D SDKCONFIG=sdkconfig.gom6 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.c2;sdkconfig.defaults.gom6" build
Select-String -Path sdkconfig.1tin, sdkconfig.gom6 -Pattern "^CONFIG_DUT_GOM|^CONFIG_DUT_C2"

cd C:\iot1\firmware\gateway\v1.1_gom_tin
idf.py -B build_dtim1 -D SDKCONFIG=sdkconfig.dtim1 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults" build
idf.py -B build_dtim10 -D SDKCONFIG=sdkconfig.dtim10 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.dtim10" build
Select-String -Path sdkconfig.dtim1, sdkconfig.dtim10 -Pattern "^CONFIG_GW_DTIM|^CONFIG_ESP_CONSOLE_UART_BAUDRATE"
```

Phải thấy:

| File | Giá trị |
|---|---|
| `sdkconfig.1tin` | `CONFIG_DUT_GOM=1`, `CONFIG_DUT_C2=y` |
| `sdkconfig.gom6` | `CONFIG_DUT_GOM=6`, `CONFIG_DUT_C2=y` |
| `sdkconfig.dtim1` | `CONFIG_GW_DTIM=1`, tốc độ `921600` |
| `sdkconfig.dtim10` | `CONFIG_GW_DTIM=10`, tốc độ `921600` |

**Cho G4**, build bản 10 phút của v1.0:

```powershell
cd C:\iot1\firmware\dut\v1.0
Set-Content -Encoding ascii sdkconfig.defaults.10p "CONFIG_DUT_RUN_MIN=10"
foreach ($c in "c0","c1","c2") {
  idf.py -B "build_${c}_10p" -D "SDKCONFIG=sdkconfig.${c}_10p" -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.$c;sdkconfig.defaults.10p" build
}
Select-String -Path sdkconfig.c?_10p -Pattern "^CONFIG_DUT_RUN_MIN"
```

Dòng cuối phải ra ba lần `CONFIG_DUT_RUN_MIN=10`.

---

# BUỔI A: T1 ĐẾN T4

## 5. Bốn lượt cần đo

Tất cả ở chế độ C2, mỗi lượt 30 phút, 359 bản tin 64 byte.

| Thứ tự | U3 nạp bản | U4 nạp bản | Phải nạp lại |
|---|---|---|---|
| **T1** không gom, DTIM 1 | `build_1tin` | `build_dtim1` | U3 và U4 |
| **T2** gom 6, DTIM 1 | `build_gom6` | `build_dtim1` | U3 |
| **T3** gom 6, DTIM 10 | `build_gom6` | `build_dtim10` | U4 |
| **T4** không gom, DTIM 10 | `build_1tin` | `build_dtim10` | U3 |

**Trong cả buổi không đổi:** vị trí ba kit và anten, dây nguồn, dây IN+ và IN−, cổng USB. Không nạp lại U1.

Buổi trước nạp U1 Logger v1.0 bản 28/12 thì giữ nguyên. Nếu đã nạp firmware khác vào U1 thì nạp lại Logger v1.0.

## 6. Kiểm tra trước khi đo (20 phút)

Dán khối này vào cả hai cửa sổ:

```powershell
$IOT = "C:\iot1"
$U1 = "COM5"; $U3 = "COM5"; $U4 = "COM6"
$IEN = 1216
function moi { (Get-ChildItem C:\iot1\pc_tools\v1.0\data -Directory -Filter "20*" | Sort-Object Name | Select-Object -Last 1).FullName }
```

**JP1 rút.** Dùng đồng hồ:

- [ ] Bật HW-131, đo **IN+ so với GND: 3,20 đến 3,40 V**. Cao hơn 3,5 V thì **tắt ngay**, dây nguồn đang cắm nhầm sang 5V
- [ ] Tắt nguồn. Đo thông mạch chân âm C1, GND của U1, U3, U4, INA226
- [ ] Kiểm tra hiệu chuẩn còn đúng: nối dây tạm từ đầu dưới R6 xuống GND, bật nguồn, đo **áp hai đầu R6** trong lúc chạy:

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --chi-logger --phut 0.35 --calib calib.json --ghi-chu "kiem tra R6"
python bai_test_pc.py trich "$(moi)\logger.csv" --gop-ms 1000 --calib calib.json --ra r6.csv
```

Lệnh thứ ba in `I trung binh ... mA`. Dòng thật (mA) = áp trên R6 (V) ÷ 35,93 × 1000. So hai số:

| Lệch | Làm gì |
|---|---|
| Dưới 1,5 % | Dùng tiếp `calib.json` |
| Từ 1,5 % trở lên | Hiệu chuẩn lại như ngày 28/12 rồi mới đo |

Tắt nguồn, **rút dây tạm khỏi R6**.

## 7. Mỗi lượt làm đúng 8 bước (khoảng 40 phút)

Ví dụ dưới là **T1**. Lượt khác thì đổi tên bản nạp và ghi chú theo bảng ở phần 5.

**1. Nạp U4** (chỉ khi bảng yêu cầu). Chỉ cắm U4:

```powershell
cd $IOT\firmware\gateway\v1.1_gom_tin
idf.py -B build_dtim1 -D SDKCONFIG=sdkconfig.dtim1 -p $U4 flash
```

**2. Nạp U3** (chỉ khi bảng yêu cầu). Theo đúng thứ tự: **tắt HW-131 → rút JP1 → rút 1 kΩ khỏi EN → cắm USB → nạp → rút USB**:

```powershell
cd $IOT\firmware\dut\v1.1_gom_tin
idf.py -B build_1tin -D SDKCONFIG=sdkconfig.1tin -p $U3 flash
```

Báo `No serial data received` thì giữ nút BOOT, nhấn EN lúc hiện `Connecting`.

**3. Nối lại:** 1 kΩ từ EN xuống GND → nối JP1 → bật HW-131. Cắm U1 và U4, tìm cổng rồi sửa `$U1`, `$U4`:

```powershell
python C:\iot1\ketqua\cong_cu\do_iot1.py tim
```

**4. Đo V0** tại IN+ so với GND bằng đồng hồ. Ghi vào sổ.

**5. Nền đầu lượt:**

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen dau T1"
$nd = moi
python do_nen.py $nd --i-en-ua $IEN --calib calib.json
```

Nền phải khoảng **6,2 mA** trước khi trừ, **5,0 mA** sau khi trừ. Ra khoảng 100 mA là chưa cắm 1 kΩ.

**6. Chạy lượt đo.** Cách khởi động này là cách đã chạy ổn ngày 29/12: **tắt HW-131, rút 1 kΩ khỏi EN**, gõ lệnh, thấy `Dang ghi ...` thì **bật HW-131**. Thay 3.27 bằng V0 vừa đo:

```powershell
python thu_log.py --logger $U1 --gateway $U4 --cau-hinh C2 --calib calib.json --v0 3.27 --phut 35 --ghi-chu "T1 khong gom DTIM1"
$T1 = moi
```

Không chạm mạch tới khi có `Da luu` (khoảng 31 phút). Lượt sau đổi `$T1` thành `$T2`, `$T3`, `$T4`.

**7. Nền cuối lượt:** nối lại 1 kΩ từ EN xuống GND, chờ 1 phút:

```powershell
python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen cuoi T1"
$nc = moi
python do_nen.py $nd $nc --i-en-ua $IEN --calib calib.json
```

Từ T2 sang T3 không nạp U3, nên nền cuối T2 dùng luôn làm nền đầu T3.

**8. Kiểm tra ngay:**

```powershell
python phan_tich_nang_luong.py $T1
```

### Nhìn trong một phút đầu là biết có đúng bản không

Cửa sổ in một dòng `#GSTAT` mỗi phút.

| Lượt | `rx_unique` tăng mỗi phút | Dòng `#GW_HDR` |
|---|---|---|
| T1 | khoảng 12, tăng đều | `gateway_v1.1`, `dtim=1` |
| T2 | khoảng 12, nhảy từng 6 | `dtim=1` |
| T3 | khoảng 12, nhảy từng 6 | `dtim=10` |
| T4 | khoảng 12, tăng đều | `dtim=10` |

Sau 2 phút mà `rx_unique` vẫn bằng 0 thì dừng (Ctrl+C), xem bảng lỗi.

### Lượt có dùng được không

| Kiểm tra | T1, T4 | T2, T3 |
|---|---|---|
| `mang.N_TX_CREATED` | 359 | 359 |
| `mang.SO_GOI_UDP` | 359 | **60** |
| `mang.ti_le_nhan_pct` | từ 99 | từ 99 |
| `mang.tre_max_s` | dưới 1 | khoảng **25** |
| `kiem_tra_GW_RX.khop` | true | true |
| `dong_bo.phan_du_max_us` | dưới 1122 | dưới 1122 |
| `cua_so_s` | khoảng 1800 | khoảng 1800 |
| Nền đầu và cuối | lệch dưới 5 % | lệch dưới 5 % |

`chat_luong.ok` có thể là `false` vì mất vài mẫu trên USB, như ba lượt ngày 29/12. Dưới 100 mẫu thì vẫn dùng, ghi vào cột ghi chú.

| Nếu | Làm gì |
|---|---|
| U3 tự khởi động lại, `rx_unique` bằng 0 | Khởi động đúng cách ở bước 6. Vẫn bị thì kiểm tra dây nguồn |
| T2 hoặc T3 ra 359 gói | Nạp nhầm bản `build_1tin` |
| T1 ra 60 gói | Nạp nhầm bản `build_gom6` |
| `rx_bad` tăng | U4 đang chạy Gateway v1.0. Nạp lại v1.1 |
| T3, T4 mất kết nối liên tục | Ghi lại, giữ log, chạy tiếp T1 và T2 trước |

## 8. Bảng so sánh

Sau khi có đủ (hoặc chỉ có một phần) các lượt:

```powershell
cd $IOT\pc_tools\v1.0
python so_sanh_gom_tin.py T1=$T1 T2=$T2 T4=$T4 T3=$T3
python C:\iot1\ketqua\cong_cu\do_iot1.py chup --ten so_sanh_gom_tin --buoc 10
```

Script đặt các lượt cạnh nhau và ghi `so_sanh_gom_tin.csv`. Điền vào sheet **So sanh gom tin** của sổ, các ô nền vàng:

| Cột sổ | Lấy từ |
|---|---|
| D, E, F, G | Tên thư mục, V0, `I_do(EN=GND)` của nền đầu và nền cuối |
| I, J | `I_tb_mA`, `E_30phut_J` |
| K | Số bản tin nhận (số đứng trước dấu `/` ở `ban_tin_nhan`) |
| N, O, P | `so_goi`, `tre_tb_s`, `tre_max_s` |
| Q, R, S | `beacon_J`, `cum_gui_J`, `ngu_J` |

**Dự kiến** (ước tính từ lượt C2 ngày 29/12, chưa ai đo): T1 khoảng 160, T2 khoảng 140, T4 khoảng 60, T3 khoảng 40 mJ mỗi bản tin. **Ra khác thì ghi số thật**, đừng đo lại chỉ vì khác dự kiến.

---

# BUỔI B: G4, D6, D7

## 9. G4: thời gian kết nối lại (khoảng 1 giờ 15)

**Không cần đồng hồ vạn năng.** Cần đồng hồ bấm giờ trên điện thoại.

U4 nạp lại bản **`build_dtim1`**. Làm lần lượt C2, C1, C0, mỗi chế độ khoảng 25 phút. Thiếu giờ thì chỉ làm C2.

1. Nạp U3 theo thứ tự an toàn ở phần 7, bước 2:

```powershell
cd $IOT\firmware\dut\v1.0
idf.py -B build_c2_10p -D SDKCONFIG=sdkconfig.c2_10p -p $U3 flash
```

2. Nối JP1, tắt HW-131, không cắm 1 kΩ. Gõ lệnh, thấy `Dang ghi ...` thì bật HW-131:

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --gateway $U4 --cau-hinh C2 --calib calib.json --v0 3.27 --phut 15 --ghi-chu "G4"
$g4 = moi
```

3. Chờ **45 giây** cho U3 vào Wi-Fi.
4. **Giữ nút EN của U4 trong 10 giây rồi thả, chờ 25 giây.** Không rút USB của U4. Lặp lại **15 lần**.
5. Phân tích:

```powershell
python phan_tich_nang_luong.py $g4
```

`mang.t_rc_s` phải có 15 số. Thiếu thì ghi số lần thật. Thời gian này gồm cả 10 giây tắt Gateway, nên ghi rõ khi điền sổ.

**Điền:** *Bai test* **E54**: số lần, trung bình, lớn nhất của từng chế độ. **Không dùng lượt G4 để tính năng lượng.**

## 10. D6, D7: tải xung (khoảng 45 phút)

Đây là phép kiểm chứng độc lập duy nhất cho năng lượng, nên cố làm nếu sửa được MOSFET.

**Sửa trước, chưa cấp điện, dùng thang Ω:**

- [ ] Hàn lại chân 2 (S) của AO3400A, hoặc thay miếng khác
- [ ] Từ **chân chip** tới chấm hàn của cả ba chân: gần 0 Ω
- [ ] Chân 2 thông với GND, chân 3 (D) thông với đầu dưới R6, chân 1 (G) nối về chân 4 của U1

JP1 rút, không có dây tạm ở R6. Nạp đúng Logger v1.0 cho U1. Đo ba số bằng đồng hồ:

1. **R-tai:** tắt nguồn, nhấc một chân R6, đo. Lần trước 35,93 Ω.
2. **V-tai và V0:** rút dây PULSE khỏi chân 4 của U1, cắm tạm vào 3V3 của U1, bật nguồn. Áp hai đầu R6 là V-tai, áp IN+ so với GND là V0. **V-tai phải khoảng 3,1 V.** Gần 0 nghĩa là MOSFET vẫn không dẫn: dừng, không chạy tiếp.
3. Tắt nguồn, cắm dây PULSE lại chân 4.

Thay ba số 3.16, 3.10, 35.93:

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --chi-logger --phut 2 --tai-xung 10 --v0 3.16 --v-tai 3.10 --r-tai 35.93 --calib calib.json --ghi-chu "D6"
python phan_tich_nang_luong.py (moi) --tai-xung
python thu_log.py --logger $U1 --chi-logger --phut 2 --tai-xung 1 --v0 3.16 --v-tai 3.10 --r-tai 35.93 --calib calib.json --ghi-chu "D7"
python phan_tich_nang_luong.py (moi) --tai-xung
```

Phải có `"dat_5pct": true`. Mức 1 % có sẵn khoảng −1 % do mạch tạo xung làm tròn.

**Điền:** `sai_lech_pct` mức 10 % vào *Bai test* **E39**, mức 1 % vào **E40**.

**Không sửa được MOSFET** thì ghi "Chưa đo được" cùng lý do. Trong báo cáo nói rõ là độ đúng của dòng dựa vào hiệu chuẩn, chưa có kiểm chứng độc lập.

---

# Gửi lại sau mỗi buổi

```powershell
cd C:\iot1
Compress-Archive -Force -Path ketqua, pc_tools\v1.0, firmware\dut\v1.1_gom_tin\main, firmware\gateway\v1.1_gom_tin\main -DestinationPath C:\iot1\ket_qua_30-12.zip
```

- [ ] File nén ở trên, có `pc_tools\v1.0\data`
- [ ] `So_ket_qua_IoT-1.xlsx` đã điền
- [ ] Nếu có sửa code thì ghi lại **sửa file nào, dòng nào, vì sao**

Lượt nào hỏng cũng giữ lại thư mục và ghi nguyên nhân, vì báo cáo cần cả các lần đo sai.
