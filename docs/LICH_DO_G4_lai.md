# Đo lại G4 ở C0, đề tài IoT-1

Lập ngày 29/12/2026. T1 đến T4 và G4 ở C1, C2 đã xong. **Bài bắt buộc còn lại chỉ có G4 ở C0**, khoảng 40 phút, tính cả build.

**Đồng hồ vạn năng:** chỉ dùng để kiểm tra đường 3,3 V trước khi nối U3. Bài này không cần đo gì thêm.

## 1. Vì sao phải đo lại

Tối 29/12, C0 có ba đoạn dài khoảng 150 đến 180 s U3 không biết đã mất mạng. Firmware DUT v1.2 sửa bằng cách: 3 gói liên tiếp không có ACK (khoảng 15 s) thì U3 tự ngắt và nối lại.

## 2. Build

Giải nén `dut_v1.2.zip` vào `C:\iot1`. Mở ESP-IDF PowerShell:

```powershell
cd C:\iot1\firmware\dut\v1.2_tu_noi_lai
idf.py -B build_c0_10p -D SDKCONFIG=sdkconfig.c0_10p -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.c0;sdkconfig.defaults.10p" set-target esp32 build
```

## 3. Nạp

U4 giữ nguyên bản `build_dtim1`. Nạp U3 theo thứ tự an toàn như các lượt trước (tắt HW-131, tháo JP1, rồi mới cắm USB vào U3):

```powershell
idf.py -B build_c0_10p -D SDKCONFIG=sdkconfig.c0_10p -p $U3 flash
```

## 4. Đo

1. Rút USB của U3, nối JP1, HW-131 vẫn tắt, không cắm 1 kΩ.
2. Gõ lệnh ghi. Thấy `Dang ghi ...` thì bật HW-131 và nhấn Enter ở cửa sổ `nhac_g4.py`:

```powershell
cd C:\iot1\pc_tools\v1.0
python thu_log.py --logger $U1 --gateway $U4 --cau-hinh C0 --calib calib.json --v0 3.28 --phut 15 --ghi-chu "G4 C0 firmware v1.2"
```

3. Làm theo `nhac_g4.py`: giữ EN của U4 10 s, thả, chờ 25 s, lặp 15 lần. **Giữ chắc nút, không nhả giữa chừng**, vì các đoạn kẹt tối 29/12 đều bắt đầu ở một lần giữ ngắn hoặc bị nhả sớm.
4. Đo **hai lượt**, vì lỗi cũ xuất hiện ở cả hai lượt. Ở lượt 2, cố ý giữ 3 lần chỉ khoảng 7 s để thử đúng tình huống gây lỗi, ghi lại là lần thứ mấy.

## 5. Đạt khi nào

- Lần tắt nào U3 cũng nối lại được, không có đoạn không ACK nào dài hơn khoảng 40 s.
- Ghi kết quả vào *Bai test* E54, giữ lại kết quả Không đạt cũ trong ghi chú.

## 6. Nếu không kịp đo

Báo cáo vẫn dùng được: ghi G4 đạt ở C1, C2, không đạt ở C0, kèm cách sửa đã viết nhưng chưa kiểm chứng.
