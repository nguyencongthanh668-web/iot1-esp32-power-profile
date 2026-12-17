/*
 * Logger v0.1.1 (Tuan 13, cap nhat 17/12 theo nhan xet GV ngay 14/12)
 * Nap cho: U1 (kit logger).
 *
 * Giu nguyen v0.1: quet I2C, doc ID INA226 (0xFE/0xFF), doc thanh ghi shunt (0x01).
 * Them moi:
 *   - Nut BOOT (GPIO0 noi xuong GND khi nhan, bat dien tro keo len noi) dung de
 *     bat/tat ghi mau. Ngat canh xuong + chong rung bang phan mem (delay 30 ms
 *     roi doc lai muc chan).
 *   - Bo dem: so lan nhan nut hop le, so lan doi muc bi loai do rung,
 *     so mau da doc (sample_idx).
 *   - Doc mau bang vTaskDelayUntil (moc tuyet doi) thay cho vTaskDelay
 *     de chu ky 1 s khong bi cong don tre.
 */
#include <stdio.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"

#define PIN_SDA     21
#define PIN_SCL     22
#define PIN_BTN     0      /* nut BOOT tren kit ESP32 */
#define INA_ADDR    0x40
#define DEBOUNCE_MS 30     /* rung co khi cua nut nhan thuong < 10-20 ms */

static const char *TAG = "logger_v0.1.1";
static i2c_master_dev_handle_t ina;
static TaskHandle_t btn_task_h;

/* Bo dem */
static volatile uint32_t isr_count;   /* so lan ngat canh xuong (ca rung)   */
static uint32_t press_count;          /* so lan nhan hop le sau chong rung  */
static uint32_t sample_idx;           /* so mau shunt da doc                */
static volatile bool dang_ghi = false;

static esp_err_t ina_read(uint8_t reg, uint16_t *val)
{
    uint8_t b[2];
    esp_err_t e = i2c_master_transmit_receive(ina, &reg, 1, b, 2, 50);
    if (e == ESP_OK) *val = ((uint16_t)b[0] << 8) | b[1];
    return e;
}

/* ISR: chi dem, tam khoa ngat chan nut va danh thuc task. Khong in, khong delay. */
static void IRAM_ATTR btn_isr(void *arg)
{
    isr_count++;
    gpio_intr_disable(PIN_BTN);
    BaseType_t hp = pdFALSE;
    vTaskNotifyGiveFromISR(btn_task_h, &hp);
    if (hp) portYIELD_FROM_ISR();
}

static void btn_task(void *arg)
{
    while (1) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);       /* Blocked cho den khi co ngat */
        uint32_t isr_truoc = isr_count;
        vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_MS));         /* cho het rung co khi */
        if (gpio_get_level(PIN_BTN) == 0) {              /* van dang nhan -> hop le */
            press_count++;
            dang_ghi = !dang_ghi;
            printf("#BTN lan %lu: %s ghi mau (t = %lld us)\n", (unsigned long)press_count,
                   dang_ghi ? "BAT" : "TAT", (long long)esp_timer_get_time());
            while (gpio_get_level(PIN_BTN) == 0)          /* cho nha nut */
                vTaskDelay(pdMS_TO_TICKS(10));
            vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_MS));     /* rung khi nha */
        } else {
            printf("#BTN bo qua xung nhieu (%lu canh)\n", (unsigned long)(isr_count - isr_truoc + 1));
        }
        gpio_intr_enable(PIN_BTN);
    }
}

static void btn_init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << PIN_BTN, .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));
    xTaskCreate(btn_task, "btn", 3072, NULL, 5, &btn_task_h);
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(PIN_BTN, btn_isr, NULL));
}

void app_main(void)
{
    i2c_master_bus_config_t bc = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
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

    btn_init();
    printf("Nhan nut BOOT de bat/tat ghi mau.\n");

    TickType_t moc = xTaskGetTickCount();
    while (1) {
        vTaskDelayUntil(&moc, pdMS_TO_TICKS(1000));      /* chu ky 1 s tinh tu moc tuyet doi */
        if (!dang_ghi) continue;
        uint16_t raw;
        if (ina_read(0x01, &raw) == ESP_OK) {
            int16_t s = (int16_t)raw;
            double i_ma = s * 2.5e-6 / 0.1 * 1000.0;
            printf("S,%lu,%lld,%d,%.3f mA\n", (unsigned long)sample_idx++,
                   (long long)esp_timer_get_time(), s, i_ma);
        } else {
            ESP_LOGE(TAG, "loi doc I2C");
        }
    }

}
