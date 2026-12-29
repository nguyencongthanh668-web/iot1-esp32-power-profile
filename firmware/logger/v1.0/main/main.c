/*
 * Logger v1.0 (Tuan 15-16) - ban hoan chinh dung cho chien dich do
 * Nap cho: U1 (kit logger), giu cap USB voi PC suot luot do.
 *
 * Them so voi v0.3:
 *  - Dieu khien tu PC qua UART (thu_log.py gui lenh), moi lenh ket thuc bang '\n':
 *      START <run_id>   bat dau ghi, in #HDR co run_id, dat lai bo dem
 *      STOP             dung ghi, in #END voi tong so mau va so mau mat
 *      CFG 1 | CFG 4    doi cau hinh INA226: 0x4125 (1,1 ms) hoac du phong 0x4325 (4,4 ms)
 *      PULSE 0|10|1     tai xung MOSFET tren GPIO4: tat / D = 10 % / D = 1 % (chu ky 20 ms)
 *      PING             tra loi #PONG (kiem tra ket noi)
 *  - Dong #STAT moi 10 s; #HDR ghi cau hinh, chu ky tai xung, phien ban.
 *  - Khi chua START, logger van doc INA226 nhung khong ghi ra UART (giu UART sach).
 * Dinh dang du lieu giu nguyen v0.3:  S,idx,t_us,raw   E,pin,level,t_us
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "esp_attr.h"

#define FW_VER "logger_v1.0"
#define PIN_SDA 21
#define PIN_SCL 22
#define PIN_ALERT 27
#define PIN_S0 32
#define PIN_S1 33
#define PIN_GWRX 19
#define PIN_PULSE 4
#define INA_ADDR 0x40

typedef struct { uint8_t type; uint8_t pin; uint8_t level; int16_t raw; uint32_t idx; int64_t t; } ev_t;
enum { EV_SAMPLE = 0, EV_EDGE = 1 };

static i2c_master_dev_handle_t ina;
static QueueHandle_t q;
static TaskHandle_t h_sample;
static volatile int64_t g_alert_t;
static volatile uint32_t g_alert_cnt, g_drop, g_idx;
static volatile bool g_running;
static uint16_t g_cfg = 0x4125;
static int g_pulse = 0;
static uint32_t g_run_id;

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
static void out(const char *s, int len) { uart_write_bytes(UART_NUM_0, s, len); }

static void IRAM_ATTR alert_isr(void *arg)
{
    g_alert_t = esp_timer_get_time();
    g_alert_cnt++;
    BaseType_t hp = pdFALSE;
    vTaskNotifyGiveFromISR(h_sample, &hp);
    if (hp) portYIELD_FROM_ISR();
}

static void IRAM_ATTR edge_isr(void *arg)
{
    if (!g_running) return;
    ev_t e = { .type = EV_EDGE, .pin = (uint8_t)(uint32_t)arg,
               .level = (uint8_t)gpio_get_level((gpio_num_t)(uint32_t)arg), .t = esp_timer_get_time() };
    BaseType_t hp = pdFALSE;
    if (xQueueSendFromISR(q, &e, &hp) != pdTRUE) g_drop++;
    if (hp) portYIELD_FROM_ISR();
}

static void sample_task(void *arg)
{
    uint32_t seen = 0;
    while (1) {
        if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20)) == 0) {
            /* 20 ms khong co ALERT: co the lan doc I2C truoc bi loi nen co ALERT chua xoa.
             * Cau hinh lai INA226 (phong khi no mat nguon) roi doc 0x06 de xoa co. */
            uint16_t bo;
            if (g_running) g_drop++;
            ina_write(0x00, g_cfg);
            ina_write(0x06, 0x0400);
            ina_read(0x06, &bo);
            continue;
        }
        int64_t t = g_alert_t;
        uint32_t cnt = g_alert_cnt;
        bool lost = (cnt - seen > 1);
        seen = cnt;
        uint16_t raw, me;
        esp_err_t er = ina_read(0x01, &raw);
        ina_read(0x06, &me);
        if (!g_running) continue;
        if (lost) g_drop++;
        if (er != ESP_OK) { g_drop++; continue; }
        ev_t e = { .type = EV_SAMPLE, .raw = (int16_t)raw, .idx = g_idx++, .t = t };
        if (xQueueSend(q, &e, 0) != pdTRUE) g_drop++;
    }
}

static void writer_task(void *arg)
{
    char line[96];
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
            out(line, len);
        }
        int64_t now = esp_timer_get_time();
        if (g_running && now - t_stat >= 10000000) {
            int len = snprintf(line, sizeof line, "#STAT,%lu,%lld,%lu\n", (unsigned long)n, (long long)gap_max, (unsigned long)g_drop);
            out(line, len);
            n = 0; gap_max = 0; t_stat = now;
        }
        if (!g_running) { t_prev = 0; t_stat = now; n = 0; gap_max = 0; }
    }
}

static void pulse_set(int duty_pct)
{
    /* LEDC 50 Hz (20 ms), do phan giai 13 bit; D = 10 % -> 2 ms bat, D = 1 % -> 0,2 ms bat */
    uint32_t d = (uint32_t)((1 << 13) * duty_pct / 100);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, d);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    g_pulse = duty_pct;
}

static void header(void)
{
    char h[160];
    int len = snprintf(h, sizeof h, "#HDR,%s,run_id=%lu,cfg=0x%04X,r_shunt=0.100,pulse_pct=%d,pulse_period_us=20000,t0_us=%lld\n",
                       FW_VER, (unsigned long)g_run_id, g_cfg, g_pulse, (long long)esp_timer_get_time());
    out(h, len);
}

static void cmd_task(void *arg)
{
    char buf[64]; int n = 0; uint8_t c;
    while (1) {
        if (uart_read_bytes(UART_NUM_0, &c, 1, pdMS_TO_TICKS(100)) != 1) continue;
        if (c == '\r') continue;
        if (c != '\n') { if (n < (int)sizeof buf - 1) buf[n++] = c; continue; }
        buf[n] = 0; n = 0;
        char r[96]; int len;
        if (!strncmp(buf, "START", 5)) {
            g_run_id = strtoul(buf + 5, NULL, 10);
            xQueueReset(q); g_idx = 0; g_drop = 0;
            header(); g_running = true;
        } else if (!strcmp(buf, "STOP")) {
            g_running = false; vTaskDelay(pdMS_TO_TICKS(200));
            len = snprintf(r, sizeof r, "#END,run_id=%lu,samples=%lu,drop=%lu\n", (unsigned long)g_run_id, (unsigned long)g_idx, (unsigned long)g_drop);
            out(r, len);
        } else if (!strncmp(buf, "CFG", 3)) {
            g_cfg = (atoi(buf + 3) == 4) ? 0x4325 : 0x4125;
            ina_write(0x00, g_cfg);
            len = snprintf(r, sizeof r, "#OK,cfg=0x%04X\n", g_cfg); out(r, len);
        } else if (!strncmp(buf, "PULSE", 5)) {
            int d = atoi(buf + 5); if (d != 10 && d != 1) d = 0;
            pulse_set(d);
            len = snprintf(r, sizeof r, "#OK,pulse_pct=%d\n", d); out(r, len);
        } else if (!strcmp(buf, "PING")) {
            out("#PONG," FW_VER "\n", strlen("#PONG," FW_VER "\n"));
        } else {
            out("#ERR,lenh_khong_hop_le\n", 23);
        }
    }
}

void app_main(void)
{
    uart_driver_install(UART_NUM_0, 1024, 32768, 0, NULL, 0);
    q = xQueueCreate(4096, sizeof(ev_t));

    i2c_master_bus_config_t bc = { .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));
    i2c_device_config_t dc = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = INA_ADDR, .scl_speed_hz = 400000 };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dc, &ina));
    uint16_t man = 0, die = 0;
    ina_read(0xFE, &man); ina_read(0xFF, &die);
    ESP_ERROR_CHECK(ina_write(0x00, g_cfg));
    ESP_ERROR_CHECK(ina_write(0x06, 0x0400));

    ledc_timer_config_t lt = { .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_13_BIT,
                               .timer_num = LEDC_TIMER_0, .freq_hz = 50, .clk_cfg = LEDC_AUTO_CLK };
    ledc_timer_config(&lt);
    ledc_channel_config_t lc = { .gpio_num = PIN_PULSE, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0,
                                 .timer_sel = LEDC_TIMER_0, .duty = 0, .hpoint = 0 };
    ledc_channel_config(&lc);

    gpio_config_t ga = { .pin_bit_mask = 1ULL << PIN_ALERT, .mode = GPIO_MODE_INPUT, .pull_up_en = 1, .intr_type = GPIO_INTR_NEGEDGE };
    gpio_config(&ga);
    gpio_config_t gm = { .pin_bit_mask = (1ULL << PIN_S0) | (1ULL << PIN_S1) | (1ULL << PIN_GWRX),
                         .mode = GPIO_MODE_INPUT, .intr_type = GPIO_INTR_ANYEDGE };
    gpio_config(&gm);

    xTaskCreatePinnedToCore(sample_task, "sample", 4096, NULL, 20, &h_sample, 1);
    xTaskCreatePinnedToCore(writer_task, "writer", 4096, NULL, 10, NULL, 0);
    xTaskCreatePinnedToCore(cmd_task, "cmd", 4096, NULL, 5, NULL, 0);

    char h[96];
    int len = snprintf(h, sizeof h, "#BOOT,%s,ina_man=0x%04X,ina_die=0x%04X\n", FW_VER, man, die);
    out(h, len);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_ALERT, alert_isr, NULL);
    gpio_isr_handler_add(PIN_S0, edge_isr, (void *)PIN_S0);
    gpio_isr_handler_add(PIN_S1, edge_isr, (void *)PIN_S1);
    gpio_isr_handler_add(PIN_GWRX, edge_isr, (void *)PIN_GWRX);
    uint16_t dummy; ina_read(0x06, &dummy);
}
