# firmware/dut

Firmware node được đo (U3, kit ESP32): gửi UDP 64 byte mỗi 5 s, marker S0 (GPIO25) và S1 (GPIO26), log sự kiện vào RAM.

Cấu hình: `sdkconfig.defaults.c0` (WIFI_PS_NONE), `.c1` (MIN_MODEM), `.c2` (MIN_MODEM + automatic light-sleep).
