# Hướng dẫn đo ngày 30/12, đề tài IoT-1

File này **thay cho** `LICH_DO_30-12.md` và `LICH_DO_G4_lai.md`. T1 đến T4 đã đo xong, không đo lại.

## 1. Hôm nay đo gì

| Thứ tự | Việc | Để làm gì | Thời gian ước tính |
|---|---|---|---|
| 1 | Chép code, build | Có sẵn các bản để nạp | 30 phút, nên làm trước ở nhà |
| 2 | Kiểm tra mạch, chụp ảnh | Ảnh mạch sau khi sửa ngày 29/12 | 25 phút |
| 3 | Đo lại I_EN | Số cũ 1216 µA cao hơn số tính 330 µA | 20 phút |
| 4 | **H4: 5 lượt, mỗi lượt 30 phút** | Đủ 3 lượt cho mỗi cấu hình | 5 × 40 phút = 3 giờ 20 |
| 5 | **G4 ở C0 với firmware v1.2** | Bài duy nhất đang không đạt | 45 phút |

Tổng khoảng 5 giờ, chưa tính build.

**Thiếu giờ thì làm theo thứ tự:** mục 2, 3 → lượt H4 số 1, 2, 3 → G4 → lượt H4 số 4, 5.

**H4 khác G4 ở chỗ nào:**

| | H4 | G4 |
|---|---|---|
| U3 nạp | v1.0, bản **30 phút** (`build_c0`, `build_c1`, `build_c2`) | v1.2, bản **10 phút** (`build_c0_10p`) |
| Trong lúc chạy | **Không chạm vào gì** | Giữ nút EN của U4 15 lần |
| Kết quả lấy | Dòng, năng lượng | Có nối lại được không |

**Đồng hồ vạn năng:** cần thang V và thang Ω. Không dùng thang mA.

## 2. Đồ cần có

- [ ] Mạch đang lắp, laptop, 2 cáp USB có dữ liệu
- [ ] Đồng hồ vạn năng
- [ ] Điện trở 1 kΩ (con đang dùng ở EN) và một con 330 Ω
- [ ] Băng dính để đánh dấu vị trí U3, U4
- [ ] Laptop: Settings → System → Power → Sleep = **Never**

---

# PHẦN A: CHUẨN BỊ

## 3. Chép code và build

Chép `dut_v1.2.zip` vào `C:\iot1`. Mở **ESP-IDF PowerShell**:

```powershell
Expand-Archive C:\iot1\dut_v1.2.zip C:\iot1 -Force
cd C:\iot1\firmware\dut\v1.2_tu_noi_lai
idf.py -B build_c0_10p -D SDKCONFIG=sdkconfig.c0_10p -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.c0;sdkconfig.defaults.10p" set-target esp32 build
Select-String -Path sdkconfig.c0_10p -Pattern "^CONFIG_DUT_C0|^CONFIG_DUT_RUN_MIN|^CONFIG_DUT_ACK_MAT"
```

Dòng cuối phải ra `CONFIG_DUT_C0=y`, `CONFIG_DUT_RUN_MIN=10`, `CONFIG_DUT_ACK_MAT_TOI_DA=3`.

Kiểm tra ba bản 30 phút của v1.0 và bản của U4 đã có sẵn trên máy chưa:

```powershell
cd C:\iot1\firmware\dut\v1.0
Get-ChildItem build_c0, build_c1, build_c2 -Filter *.bin | Select-Object Directory, Name, LastWriteTime
Get-ChildItem C:\iot1\firmware\gateway\v1.1_gom_tin\build_dtim1 -Filter *.bin
```

Có đủ thì **không build lại**. Nếu đo trên máy khác hoặc bị thiếu:

```powershell
cd C:\iot1\firmware\dut\v1.0
foreach ($c in "c0","c1","c2") {
  idf.py -B "build_$c" -D "SDKCONFIG=sdkconfig.$c" -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.$c" build
}
cd C:\iot1\firmware\gateway\v1.1_gom_tin
idf.py -B build_dtim1 -D SDKCONFIG=sdkconfig.dtim1 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults" build
```

## 4. Mở hai cửa sổ

**ESP-IDF PowerShell** để nạp, **PowerShell thường** để chạy Python. Dán khối này vào **cả hai**:

```powershell
$IOT = "C:\iot1"
$U1 = "COM5"; $U3 = "COM5"; $U4 = "COM6"
$IEN = 1216
function moi { (Get-ChildItem C:\iot1\pc_tools\v1.0\data -Directory -Filter "20*" | Sort-Object Name | Select-Object -Last 1).FullName }
```

Số COM thay đổi mỗi lần cắm. Tìm cổng bằng lệnh dưới rồi sửa `$U1`, `$U3`, `$U4`:

```powershell
python C:\iot1\ketqua\cong_cu\do_iot1.py tim
```

## 5. Kiểm tra mạch

**Tắt HW-131, rút JP1, rút USB của U3.** Không bao giờ vừa cắm USB vào U3 vừa nối JP1.

- [ ] Đo thông mạch từ GND của HW-131 tới GND của U1, U3, **U4**, INA226 và chân âm tụ C1. Tất cả phải kêu
- [ ] IN+ với GND **không** được kêu
- [ ] Bật HW-131, đo IN+ so với GND: **3,20 đến 3,40 V**. Trên 3,5 V thì **tắt ngay**, dây nguồn đang cắm nhầm sang 5V
- [ ] Đặt U3 và U4 cách nhau như tối 29/12, **dán băng dính đánh dấu**, giữ nguyên tới hết ngày

**Kiểm tra hiệu chuẩn còn đúng:** nối dây tạm từ đầu dưới R6 xuống GND, cắm U1, bật HW-131, đo áp hai đầu R6 trong lúc lệnh chạy:

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --chi-logger --phut 0.35 --calib calib.json --ghi-chu "kiem tra R6"
python bai_test_pc.py trich "$(moi)\logger.csv" --gop-ms 1000 --calib calib.json --ra r6.csv
```

Dòng thật (mA) = áp trên R6 (V) ÷ 35,93 × 1000. So với `I trung binh` mà lệnh thứ hai in ra. Lệch dưới 1,5 % thì dùng tiếp `calib.json`. Lệch hơn thì dừng, nhắn lại trước khi đo tiếp.

Xong thì tắt nguồn, **rút dây tạm khỏi R6**. R6 nóng, đừng chạm.

## 6. Chụp ảnh mạch

Chụp ảnh gốc, đủ sáng, không vẽ hay ghi chú lên ảnh:

| Ảnh | Đặt tên |
|---|---|
| Toàn cảnh, thấy cả U1, U3, U4, INA226, HW-131 | `Mạch toàn cảnh 30-12.jpg` |
| HW-131 và dây nguồn | `Nguồn HW-131 30-12.jpg` |
| INA226, tụ C1, dây GND thêm | `INA226 và tụ C1 30-12.jpg` |
| MOSFET và R6 | `MOSFET và R6 30-12.jpg` |
| Dây GND của U4 | `Dây GND của U4 30-12.jpg` |

Tải lên thư mục minh chứng trên Drive. Đo ngày khác thì đổi ngày trong tên theo **ngày chụp thật**.

---

# PHẦN B: ĐO LẠI I_EN

## 7. Vì sao phải đo lại

Khi đo dòng nền, EN của U3 được kéo xuống GND qua con 1 kΩ. Lần trước con này có áp 1,21 V, tức 1216 µA. Nếu trên kit chỉ có điện trở kéo lên 10 kΩ thì phải khoảng 300 µA. Số này trừ vào mọi kết quả: sai 0,1 mA làm T3 lệch khoảng 3,5 %.

Có thêm một điểm cần kiểm tra. Theo datasheet ESP32, chân EN phải dưới khoảng 0,6 V mới chắc chắn là tắt chip, mà ở đây là 1,21 V. Đo thêm với 330 Ω thì EN xuống thấp hơn. Nếu dòng nền **sau khi trừ** vẫn như cũ thì số đang dùng là đúng.

## 8. Các bước đo

**Bước 1, chưa cấp điện** (HW-131 tắt, JP1 rút, USB của U3 rút, chưa cắm 1 kΩ). Đo Ω:

| Đo | Ghi |
|---|---|
| Con 1 kΩ, đo rời | R1 = ...... Ω (lần trước 995) |
| Con 330 Ω, đo rời | R2 = ...... Ω |
| Giữa chân EN và chân 3V3 của U3 | ...... Ω |
| Như dòng trên, đảo hai que đo | ...... Ω |

**Bước 2, với 1 kΩ.** Nối 1 kΩ từ EN xuống GND → nối JP1 → bật HW-131, chờ 1 phút. Đo áp hai đầu con 1 kΩ: V1 = ...... V.

**I_EN (µA) = V1 ÷ R1 × 1 000 000.** Ví dụ 1,21 ÷ 995 × 1 000 000 = 1216.

```powershell
cd $IOT\pc_tools\v1.0
Copy-Item calib.json calib_thu.json
$IEN1 = 1216        # thay bang so vua tinh
python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen EN qua 1k"
python do_nen.py (moi) --i-en-ua $IEN1 --calib calib_thu.json
```

**Bước 3, với 330 Ω.** Tắt HW-131, thay 1 kΩ bằng 330 Ω, bật lại, chờ 1 phút. Đo áp hai đầu con 330 Ω: V2 = ...... V. Tính I_EN bằng V2 ÷ R2:

```powershell
$IEN2 = 1600        # thay bang so vua tinh
python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen EN qua 330"
python do_nen.py (moi) --i-en-ua $IEN2 --calib calib_thu.json
```

**Bước 4.** So số cuối dòng `I_nen = ...` của hai lần:

| Hai số `I_nen` | Làm gì |
|---|---|
| Lệch dưới 0,1 mA | Số nền đáng tin. Gõ `$IEN = ` số của bước 2 ở cả hai cửa sổ |
| Lệch từ 0,1 mA | Vẫn đo tiếp như thường với 1 kΩ, ghi lại cả hai số. Log gốc còn giữ nên tính lại được |

**Tắt HW-131, cắm lại con 1 kΩ.** Từ đây về sau chỉ dùng 1 kΩ như các lượt trước.

**Điền:** I_EN vào sheet *Thong so chung* **B14**. Các số còn lại ghi vào ô ghi chú **I43** của *Bai test*, viết tiếp sau phần cũ.

---

# PHẦN C: H4, NĂM LƯỢT 30 PHÚT

## 9. Thứ tự đo

| Lượt | Cấu hình | Bản nạp cho U3 | Dòng trong sheet *Luot do* | Biến |
|---|---|---|---|---|
| 1 | **C0** | `build_c0` | dòng 7 | `$a1` |
| 2 | **C1** | `build_c1` | dòng 5 | `$b1` |
| 3 | **C2** | `build_c2` | dòng 6 | `$c1` |
| 4 | **C0** | `build_c0` | dòng 9 | `$a2` |
| 5 | **C1** | `build_c1` | dòng 10 | `$b2` |

Dòng 8 (C2) để trống. Lượt T1 tối 29/12 được tính là lượt C2 thứ hai, mình điền sau.

Đo xen kẽ như vậy để nguồn nóng dần hoặc sóng thay đổi trong ngày không dồn hết vào một cấu hình.

**U4 nạp một lần trước lượt 1**, dùng cho cả ngày. Nếu U4 vẫn đang chạy `build_dtim1` từ tối 29/12 thì bỏ qua. Không chắc thì nạp lại:

```powershell
cd $IOT\firmware\gateway\v1.1_gom_tin
idf.py -B build_dtim1 -D SDKCONFIG=sdkconfig.dtim1 -p $U4 flash
```

**Không nạp lại U1.**

## 10. Mỗi lượt làm đúng 7 bước

Ví dụ dưới là **lượt 1, C0**. Lượt khác đổi `c0`, `C0`, `$a1` và ghi chú theo bảng trên.

**1. Nạp U3.** Tắt HW-131 → rút JP1 → rút 1 kΩ → cắm USB vào U3 → nạp → **rút USB**:

```powershell
cd $IOT\firmware\dut\v1.0
idf.py -B build_c0 -D SDKCONFIG=sdkconfig.c0 -p $U3 flash
```

Báo `No serial data received` thì giữ nút BOOT, nhấn EN lúc hiện `Connecting`. Lần nạp đầu, chép lại dòng `MAC: ...` để điền Bảng 14.2 của báo cáo.

**2. Nối lại:** 1 kΩ từ EN xuống GND → nối JP1 → bật HW-131. Cắm U1, U4, tìm lại cổng COM. Chờ 2 phút.

**3. Đo V0** tại IN+ so với GND: ...... V.

**4. Nền đầu:**

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen dau C0"
$nd = moi
python do_nen.py $nd --i-en-ua $IEN --calib calib.json
```

`I_do(EN=GND)` phải khoảng **6,2 mA**. Ra vài chục mA là chưa cắm 1 kΩ.

**5. Chạy lượt đo.** Làm đúng thứ tự này, vì ngày 29/12 bật nguồn trước rồi mới rút 1 kΩ thì U3 bị khởi động lại liên tục:

1. **Tắt HW-131, rút 1 kΩ khỏi EN.**
2. Gõ lệnh, thay 3.28 bằng V0 vừa đo:

```powershell
python thu_log.py --logger $U1 --gateway $U4 --cau-hinh C0 --calib calib.json --v0 3.28 --phut 35 --ghi-chu "H4 C0 30-12"
$a1 = moi
```

3. Thấy `Dang ghi ...` thì **bật HW-131**.
4. Không chạm mạch, không đi lại sát hai kit, tới khi có `Da luu` (khoảng 31 phút).

Mỗi phút có một dòng `#GSTAT`. `rx_unique` phải tăng khoảng **12 mỗi phút**. Sau 2 phút vẫn bằng 0 thì bấm Ctrl+C và xem bảng lỗi ở dưới.

**6. Nền cuối:** nối lại 1 kΩ từ EN xuống GND, chờ 1 phút:

```powershell
python thu_log.py --logger $U1 --chi-logger --phut 1 --calib calib.json --ghi-chu "nen cuoi C0"
$nc = moi
python do_nen.py $nd $nc --i-en-ua $IEN --calib calib.json
```

**7. Kiểm tra ngay:**

```powershell
python phan_tich_nang_luong.py $a1
```

### Lượt có dùng được không

| Kiểm tra | Phải thấy |
|---|---|
| `mang.N_TX_CREATED` và `RX_UNIQUE` | 359 và từ 356 trở lên |
| `cua_so_s` | khoảng 1800 |
| `kiem_tra_GW_RX.khop` | true |
| `dong_bo.phan_du_max_us` | dưới 1122 |
| Nền đầu và nền cuối | lệch dưới 5 % |
| `mang.rssi_tb_dbm` | năm lượt chênh nhau **không quá 3 dB** |

`chat_luong.ok` ra `false` và có dòng `CANH BAO` chỉ vì mất vài mẫu trên đường USB, như các lượt ngày 29/12. Dưới 100 mẫu thì vẫn dùng.

**Số của ngày 29/12 để so:** C0 98,41 mA; C1 28,65 mA; C2 9,79 và 10,26 mA. **Ra khác thì ghi số thật**, không đo lại chỉ vì khác số cũ.

### Nếu có lỗi

| Hiện tượng | Làm gì |
|---|---|
| `rx_unique` bằng 0 | Tắt HW-131, chạy lại đúng thứ tự ở bước 5 |
| Quá 35 phút chưa có `Da luu` | U3 đã khởi động lại giữa chừng. Kiểm tra dây nguồn, đo lại lượt đó |
| Lượt dừng sau khoảng 11 phút | Nạp nhầm bản `_10p` |
| Dòng C1 hoặc C2 gần 98 mA | Nạp nhầm bản C0 |
| RSSI chênh quá 3 dB | Kiểm tra băng dính đánh dấu và anten. Vẫn giữ kết quả, ghi vào ghi chú |

**Lượt hỏng không xóa.** Giữ thư mục và ghi lý do, vì báo cáo cần cả các lần đo sai.

## 11. Bảng so sánh năm lượt

```powershell
cd $IOT\pc_tools\v1.0
python so_sanh_gom_tin.py C0_a=$a1 C0_b=$a2 C1_a=$b1 C1_b=$b2 C2_a=$c1
Copy-Item so_sanh_gom_tin.csv so_sanh_H4_30-12.csv
python C:\iot1\ketqua\cong_cu\do_iot1.py chup --ten so_sanh_H4_30-12 --buoc 11
```

Thiếu lượt nào thì bỏ lượt đó khỏi lệnh. Đóng PowerShell giữa chừng thì biến bị mất, gõ thẳng đường dẫn thư mục thay cho biến.

**Điền sheet *Luot do*:**

| Cột | Số | Cột | Số |
|---|---|---|---|
| C | Tên thư mục | J | `E_J` |
| D | Giờ bắt đầu | K | `mJ_moi_ban_tin` |
| E | V0 | L | `duty_giao_tiep_pct` |
| F | Nền đầu, `I_do(EN=GND)` | M | `mang.ti_le_nhan_pct` |
| G | Nền cuối, `I_do(EN=GND)` | N | `mat_theo_dt` |
| H | **Không gõ**, có công thức | O | Đạt / Không đạt |
| I | `I_tb_mA` | P | RSSI và ghi chú |

**H4 đạt khi** mọi lượt C0 có dòng lớn hơn mọi lượt C1, và mọi lượt C1 lớn hơn mọi lượt C2. Điền *Bai test* **E56, F56, G56**.

---

# PHẦN D: G4 Ở C0

## 12. Nạp

Tắt HW-131 → rút JP1 → rút 1 kΩ → cắm USB vào U3:

```powershell
cd $IOT\firmware\dut\v1.2_tu_noi_lai
idf.py -B build_c0_10p -D SDKCONFIG=sdkconfig.c0_10p -p $U3 flash
```

**Rút USB**, nối JP1. HW-131 vẫn tắt, **không cắm 1 kΩ**. U4 giữ nguyên bản `build_dtim1`. Bài này không cần đo nền.

## 13. Đo hai lượt

**Lượt 1:**

1. Cửa sổ thứ hai: `python C:\iot1\ketqua\cong_cu\nhac_g4.py`, để đó, chưa nhấn Enter.
2. Cửa sổ thứ nhất:

```powershell
cd $IOT\pc_tools\v1.0
python thu_log.py --logger $U1 --gateway $U4 --cau-hinh C0 --calib calib.json --v0 3.28 --phut 15 --ghi-chu "G4 C0 v1.2 luot 1"
$g1 = moi
```

3. Thấy `Dang ghi ...` thì **bật HW-131 và nhấn Enter ở cửa sổ `nhac_g4.py` cùng lúc**.
4. Làm theo tiếng bíp: giữ nút **EN của U4** 10 giây rồi thả, chờ 25 giây, đủ 15 lần. Giữ chắc, không nhả giữa chừng. Không rút USB của U4.
5. Chờ `Da luu`, rồi tắt HW-131.

**Lượt 2:** làm lại như trên, đổi ghi chú thành `"G4 C0 v1.2 luot 2"` và biến thành `$g2`. Ở các lần **4, 8, 12 chỉ giữ khoảng 7 giây rồi thả**. Các đoạn bị kẹt tối 29/12 đều bắt đầu ở một lần giữ ngắn hoặc nhả sớm, nên lượt này thử đúng tình huống đó.

```powershell
python phan_tich_nang_luong.py $g1
python phan_tich_nang_luong.py $g2
```

**Đạt khi** lần nào U3 cũng nối lại được và không có đoạn không ACK nào dài hơn khoảng 40 giây. Không có `t_rc_s` đủ 15 số cũng chưa phải là hỏng, mình sẽ đếm lại từ log gốc.

**Điền:** *Bai test* **E54**. Giữ kết quả Không đạt của v1.0 trong ghi chú **I54**. **Không dùng hai lượt này để tính năng lượng.**

---

# Gửi lại sau khi đo

```powershell
cd C:\iot1
Compress-Archive -Force -Path ketqua, pc_tools\v1.0 -DestinationPath C:\iot1\ket_qua_30-12.zip
```

- [ ] `ket_qua_30-12.zip`, bên trong có `pc_tools\v1.0\data`
- [ ] `So_ket_qua_IoT-1.xlsx` đã điền
- [ ] Các số ở mục 8 (R1, R2, V1, V2, điện trở EN đến 3V3)
- [ ] 5 ảnh mạch đã lên Drive
- [ ] Ai làm lượt nào, để điền bảng phân công của Tuần 17
- [ ] Nếu có sửa dây hoặc code: sửa chỗ nào, vì sao
