# hardware

| File | Nội dung |
|---|---|
| `Mach_do_cong_suat_ESP32.pdsprj` | Sơ đồ cũ, giữ lại để đối chiếu |
| `Mach_do_cong_suat_ESP32_26-12.pdsprj` | Sơ đồ đang dùng, cập nhật 26/12/2026 |
| `So_do_nguyen_ly_26-12.png` | Hình xuất từ Proteus của sơ đồ đang dùng |
| `BOM_IoT-1_26-12.xlsx` | Danh sách linh kiện |

Thay đổi so với sơ đồ cũ:

- Thêm R7 = 3,3 kΩ từ ALERT (GPIO27 của U1) lên 3V3 của U1. Thiếu R7 thì ALERT sinh xung thừa (16 đến 42 lần trong 10 000 mẫu), có R7 thì còn 0.
- U5 là module HW-131, có sẵn AMS1117-3.3.
- Khi lắp phải có một dây nối thẳng GND của U3 với GND của U1.
