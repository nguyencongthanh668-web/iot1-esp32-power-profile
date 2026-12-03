/*
 * Logger v0.1 (Tuan 13-14) - kiem tra ket noi I2C voi INA226
 * Nap cho: U1 (kit logger). Muc tieu: moc G1 (doc dung ID INA226).
 *
 * - Quet bus I2C (SDA = GPIO21, SCL = GPIO22, 400 kHz), in dia chi tim thay.
 * - Doc thanh ghi 0xFE (ma nha san xuat, mong doi 0x5449) va 0xFF (ma chip, 0x2260).
 * - Doc 1 gia tri shunt moi 1 s o che do mac dinh cua INA226 de thay so thay doi.
 * Chua dung ngat, chua do lien tuc: day la buoc kiem tra phan cung.
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

#define PIN_SDA 21
#define PIN_SCL 22
#define INA_ADDR 0x40
static const char *TAG = "logger_v0.1";
static i2c_master_dev_handle_t ina;

static esp_err_t ina_read(uint8_t reg, uint16_t *val)
{
    uint8_t b[2];
    esp_err_t e = i2c_master_transmit_receive(ina, &reg, 1, b, 2, 50);
    if (e == ESP_OK) *val = ((uint16_t)b[0] << 8) | b[1];
    return e;
}

void app_main(void)
{
    i2c_master_bus_config_t bc = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,   /* module INA226 da co pull-up, them noi bo cho chac */
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));

    printf("Quet I2C...\n");
    for (uint8_t a = 0x08; a < 0x78; a++)
        if (i2c_master_probe(bus, a, 20) == ESP_OK) printf("  thay thiet bi o 0x%02X\n", a);

    i2c_device_config_t dc = { .dev_addr_length = I2C_ADDR_BIT_LEN_7,
                               .device_address = INA_ADDR, .scl_speed_hz = 400000 };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dc, &ina));

    uint16_t man = 0, die = 0;
    ina_read(0xFE, &man); ina_read(0xFF, &die);
    printf("INA226: manufacturer = 0x%04X (mong doi 0x5449), die = 0x%04X (mong doi 0x2260) -> %s\n",
           man, die, (man == 0x5449 && die == 0x2260) ? "DAT" : "KHONG DAT");

    while (1) {
        uint16_t raw;
        if (ina_read(0x01, &raw) == ESP_OK) {
            int16_t s = (int16_t)raw;                   /* thanh ghi shunt co dau */
            double i_ma = s * 2.5e-6 / 0.1 * 1000.0;     /* 2,5 uV/bit, shunt 0,1 ohm */
            printf("raw_shunt = %6d  ->  I = %8.3f mA\n", s, i_ma);
        } else {
            ESP_LOGE(TAG, "loi doc I2C");
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
