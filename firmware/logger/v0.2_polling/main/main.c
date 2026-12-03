/*
 * Logger v0.2 (Tuan 14) - doc INA226 lien tuc bang cach hoi vong (polling)
 * Nap cho: U1 (kit logger). Dung cho: hieu chuan tinh (tai dien tro), do dong nen kit.
 *
 * - INA226 cau hinh 0x4325: chi do shunt, lien tuc, 1,1 ms x AVG 4 = 4,4 ms/mau.
 *   (Chua dung 0x4125 vi UART 115200 baud khong kip truyen 900 mau/s.)
 * - Vong lap doc Mask/Enable (0x06), khi co co CVRF (bit 3) thi doc Shunt (0x01).
 * - In CSV qua USB: S,sample_index,t_us,raw_shunt
 * - Moi 10 s in dong thong ke: #STAT,so_mau,khoang_mau_lon_nhat_us,I_tb_mA
 *
 * Han che (se sua o v0.3): polling ton CPU va I2C, timestamp lay luc doc xong
 * (tre hon thoi diem chuyen doi), chua bat canh marker.
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_timer.h"

#define PIN_SDA 21
#define PIN_SCL 22
#define INA_ADDR 0x40
#define INA_CFG  0x4325
#define R_SHUNT  0.1

static i2c_master_dev_handle_t ina;

static esp_err_t ina_read(uint8_t reg, uint16_t *v)
{
    uint8_t b[2];
    esp_err_t e = i2c_master_transmit_receive(ina, &reg, 1, b, 2, 20);
    if (e == ESP_OK) *v = ((uint16_t)b[0] << 8) | b[1];
    return e;
}
static esp_err_t ina_write(uint8_t reg, uint16_t v)
{
    uint8_t b[3] = { reg, v >> 8, v & 0xFF };
    return i2c_master_transmit(ina, b, 3, 20);
}

void app_main(void)
{
    i2c_master_bus_config_t bc = { .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));
    i2c_device_config_t dc = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = INA_ADDR, .scl_speed_hz = 400000 };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dc, &ina));

    ESP_ERROR_CHECK(ina_write(0x00, INA_CFG));
    printf("#HDR,logger_v0.2,cfg=0x%04X,r_shunt=%.3f\n", INA_CFG, R_SHUNT);

    uint32_t idx = 0, n_win = 0;
    int64_t t_prev = esp_timer_get_time(), t_stat = t_prev, gap_max = 0;
    double sum_ma = 0;
    while (1) {
        uint16_t me, raw;
        if (ina_read(0x06, &me) != ESP_OK || !(me & 0x0008)) { vTaskDelay(1); continue; } /* chua co mau: nhuong CPU 1 ms */
        if (ina_read(0x01, &raw) != ESP_OK) { printf("#ERR,i2c\n"); continue; }
        int64_t t = esp_timer_get_time();
        int16_t s = (int16_t)raw;
        printf("S,%lu,%lld,%d\n", (unsigned long)idx++, (long long)t, s);
        if (t - t_prev > gap_max) gap_max = t - t_prev;
        t_prev = t; n_win++; sum_ma += s * 2.5e-6 / R_SHUNT * 1000.0;
        if (t - t_stat >= 10000000) {
            printf("#STAT,%lu,%lld,%.3f\n", (unsigned long)n_win, (long long)gap_max, sum_ma / n_win);
            n_win = 0; sum_ma = 0; gap_max = 0; t_stat = t;
        }
    }
}
