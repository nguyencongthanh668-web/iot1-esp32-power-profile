/*
 * Logger v0.3 (Tuan 14) - lay mau bang ngat ALERT, bat canh marker bang ngat
 * Nap cho: U1 (kit logger). Muc tieu: moc G2 (30 phut, khoang mau <= 10 ms, khong mat mau).
 *
 * Thay doi so voi v0.2:
 *  - INA226 cau hinh 0x4125 (chi shunt, lien tuc, 1,1 ms/mau, ~900 mau/s).
 *  - ALERT (GPIO27) bao mau moi: ISR chi lay timestamp va bao cho task doc.
 *  - Task doc (core 1, uu tien cao) doc I2C, task ghi (core 0) ghi CSV qua UART 921 600 baud.
 *  - Bat moi canh cua S0 (GPIO32), S1 (GPIO33), GW_RX (GPIO19), khong bat pull noi.
 *  - Dem mau bi mat (hang doi day hoac task doc khong kip).
 * Dinh dang:  S,idx,t_us,raw    E,pin,level,t_us    #STAT,n_10s,gap_max_us,drop_total
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_timer.h"

#define PIN_SDA 21
#define PIN_SCL 22
#define PIN_ALERT 27
#define PIN_S0 32
#define PIN_S1 33
#define PIN_GWRX 19
#define INA_ADDR 0x40
#define INA_CFG  0x4125

typedef struct { uint8_t type; uint8_t pin; uint8_t level; int16_t raw; uint32_t idx; int64_t t; } ev_t;
enum { EV_SAMPLE = 0, EV_EDGE = 1 };

static i2c_master_dev_handle_t ina;
static QueueHandle_t q;
static TaskHandle_t h_sample;
static volatile int64_t g_alert_t;
static volatile uint32_t g_alert_cnt, g_drop;

static esp_err_t ina_read(uint8_t reg, uint16_t *v)
{
    uint8_t b[2];
    esp_err_t e = i2c_master_transmit_receive(ina, &reg, 1, b, 2, 5);
    if (e == ESP_OK) *v = ((uint16_t)b[0] << 8) | b[1];
    return e;
}
static esp_err_t ina_write(uint8_t reg, uint16_t v)
{
    uint8_t b[3] = { reg, v >> 8, v & 0xFF };
    return i2c_master_transmit(ina, b, 3, 20);
}

static void alert_isr(void *arg)
{
    g_alert_t = esp_timer_get_time();
    g_alert_cnt++;
    BaseType_t hp = pdFALSE;
    vTaskNotifyGiveFromISR(h_sample, &hp);
    if (hp) portYIELD_FROM_ISR();
}

static void edge_isr(void *arg)
{
    ev_t e = { .type = EV_EDGE, .pin = (uint8_t)(uint32_t)arg,
               .level = (uint8_t)gpio_get_level((gpio_num_t)(uint32_t)arg), .t = esp_timer_get_time() };
    BaseType_t hp = pdFALSE;
    if (xQueueSendFromISR(q, &e, &hp) != pdTRUE) g_drop++;
    if (hp) portYIELD_FROM_ISR();
}

static void sample_task(void *arg)
{
    uint32_t idx = 0, seen = 0;
    while (1) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        int64_t t = g_alert_t;
        uint32_t cnt = g_alert_cnt;
        if (cnt - seen > 1) g_drop += cnt - seen - 1;   /* co ALERT bi bo qua */
        seen = cnt;
        uint16_t raw, me;
        if (ina_read(0x01, &raw) != ESP_OK) { g_drop++; continue; }
        ina_read(0x06, &me);                             /* doc Mask/Enable de xoa co CVRF */
        ev_t e = { .type = EV_SAMPLE, .raw = (int16_t)raw, .idx = idx++, .t = t };
        if (xQueueSend(q, &e, 0) != pdTRUE) g_drop++;
    }
}

static void writer_task(void *arg)
{
    char line[64];
    ev_t e;
    int64_t t_prev = 0, gap_max = 0, t_stat = esp_timer_get_time();
    uint32_t n = 0;
    while (1) {
        if (xQueueReceive(q, &e, pdMS_TO_TICKS(100)) == pdTRUE) {
            int len;
            if (e.type == EV_SAMPLE) {
                len = snprintf(line, sizeof line, "S,%lu,%lld,%d\n", (unsigned long)e.idx, (long long)e.t, e.raw);
                if (t_prev && e.t - t_prev > gap_max) gap_max = e.t - t_prev;
                t_prev = e.t; n++;
            } else {
                len = snprintf(line, sizeof line, "E,%u,%u,%lld\n", e.pin, e.level, (long long)e.t);
            }
            uart_write_bytes(UART_NUM_0, line, len);
        }
        int64_t now = esp_timer_get_time();
        if (now - t_stat >= 10000000) {
            int len = snprintf(line, sizeof line, "#STAT,%lu,%lld,%lu\n", (unsigned long)n, (long long)gap_max, (unsigned long)g_drop);
            uart_write_bytes(UART_NUM_0, line, len);
            n = 0; gap_max = 0; t_stat = now;
        }
    }
}

void app_main(void)
{
    uart_driver_install(UART_NUM_0, 256, 32768, 0, NULL, 0);
    q = xQueueCreate(4096, sizeof(ev_t));

    i2c_master_bus_config_t bc = { .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));
    i2c_device_config_t dc = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = INA_ADDR, .scl_speed_hz = 400000 };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dc, &ina));
    ESP_ERROR_CHECK(ina_write(0x00, INA_CFG));
    ESP_ERROR_CHECK(ina_write(0x06, 0x0400));          /* CNVR: ALERT bao chuyen doi xong */

    /* ALERT: cuc mo, kich muc thap -> bat pull-up noi, ngat canh xuong */
    gpio_config_t ga = { .pin_bit_mask = 1ULL << PIN_ALERT, .mode = GPIO_MODE_INPUT,
                         .pull_up_en = 1, .intr_type = GPIO_INTR_NEGEDGE };
    gpio_config(&ga);
    /* Marker: khong pull noi (dong pull se di qua shunt cua DUT) */
    gpio_config_t gm = { .pin_bit_mask = (1ULL << PIN_S0) | (1ULL << PIN_S1) | (1ULL << PIN_GWRX),
                         .mode = GPIO_MODE_INPUT, .intr_type = GPIO_INTR_ANYEDGE };
    gpio_config(&gm);

    xTaskCreatePinnedToCore(sample_task, "sample", 4096, NULL, 20, &h_sample, 1);
    xTaskCreatePinnedToCore(writer_task, "writer", 4096, NULL, 10, NULL, 0);

    char hdr[96];
    int len = snprintf(hdr, sizeof hdr, "#HDR,logger_v0.3,cfg=0x%04X,r_shunt=0.100\n", INA_CFG);
    uart_write_bytes(UART_NUM_0, hdr, len);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_ALERT, alert_isr, NULL);
    gpio_isr_handler_add(PIN_S0, edge_isr, (void *)PIN_S0);
    gpio_isr_handler_add(PIN_S1, edge_isr, (void *)PIN_S1);
    gpio_isr_handler_add(PIN_GWRX, edge_isr, (void *)PIN_GWRX);
    uint16_t dummy; ina_read(0x06, &dummy);            /* xoa co cu de ALERT bat dau chay */
}
