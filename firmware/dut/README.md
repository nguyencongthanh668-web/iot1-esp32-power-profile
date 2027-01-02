# firmware/dut

Firmware node được đo (U3, kit ESP32): gửi UDP 64 byte mỗi 5 s, marker S0 (GPIO25) và S1 (GPIO26), log sự kiện vào RAM.

Cấu hình: `sdkconfig.defaults.c0` (WIFI_PS_NONE), `.c1` (MIN_MODEM), `.c2` (MIN_MODEM + automatic light-sleep).

`v1.1_gom_tin`: tạo bản tin mỗi 5 s, gom `DUT_GOM` bản tin (1 đến 16) rồi gửi trong một gói. Dùng `sdkconfig.defaults.gom6` để gom 6. Đã chạy trên kit tối 29/12 (T1 đến T4).

`v1.2_tu_noi_lai`: như v1.1, thêm tự ngắt và nối lại Wi-Fi sau `DUT_ACK_MAT_TOI_DA` gói liên tiếp không có ACK (mặc định 3). Đã chạy bài G4 ngày 02/01/2027: 30/30 lần nối lại. Đoạn tự ngắt chưa phải chạy lần nào trong hai lượt đó.
