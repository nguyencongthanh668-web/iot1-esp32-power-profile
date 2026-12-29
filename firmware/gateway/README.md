# firmware/gateway

Firmware Gateway (U4): SoftAP kênh/beacon/DTIM cố định, nhận UDP và trả ACK theo protocol_v1, xung GW_RX (GPIO25) mỗi gói hợp lệ.

`v1.1_gom_tin`: đọc được gói chứa nhiều bản tin, trả một ACK cho cả gói. Dùng `sdkconfig.defaults.dtim10` để đặt DTIM 10. Đã biên dịch được, **chưa chạy trên kit**. DUT v1.1 phải đi cùng Gateway v1.1.
