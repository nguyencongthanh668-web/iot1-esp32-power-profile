/*
 * test_khong_dung - so sanh CO DUNG va KHONG DUNG tung khoi phan cung (IoT-1)
 * Nap cho: U1 (kit Logger), INA226 noi nhu so do, co dien tro 3,3 k o ALERT. Ho tai cung chay duoc.
 * Mo "idf.py monitor" (115200), go mot phim. Moi bai chay hai lan: co dung va khong dung.
 *
 *  1  Hen gio: vTaskDelay (tre tuong doi) / vTaskDelayUntil / esp_timer, moi chu ky co 20 ms xu ly
 *  2  Cho bang vong lap (busy wait) / cho o trang thai Blocked: CPU con ranh bao nhieu
 *  3  Hoi vong INA226 moi 1 ms / ngat ALERT
 *  4  ISR dai / ISR ngan: co bo sot xung khong (tu noi trong chip, khong can day)
 *  5  Ghi thang trong task lay mau / qua hang doi, khi duong ra bi nghen 50 ms
 *  6  Task lay mau uu tien thap / uu tien cao, khi co task khac chiem CPU
 *  7  I2C 100 kHz / 400 kHz khi lay mau lien tuc
 *  8  Tao xung 200 us bang vTaskDelay / vong lap cho / LEDC
 *  9  Hai loi cung cong mot bien: khong khoa / co khoa (critical section)
 *  0  Nut BOOT: khong chong rung / chong rung 30 ms (nhan 10 lan trong 15 s)
 *  b  Bon cach lay mau: chi delay / chi timer / chi ngat / ngat va timer
 *  a  Chay lan luot 1 den 9
 */
#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "soc/gpio_reg.h"
#include "soc/io_mux_reg.h"
#include "soc/gpio_periph.h"

#define PIN_SDA 21
#define PIN_SCL 22
#define PIN_ALERT 27
#define PIN_BTN 0
#define PIN_OUT 18                 /* vua phat vua doc lai, khong noi ra ngoai */
#define INA_ADDR 0x40
#define T_MAU 1122.0               /* chu ky mau that do duoc o bai C1 (us) */

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t ina;
static TaskHandle_t h_main;
static SemaphoreHandle_t s_xong;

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
static void i2c_speed(uint32_t hz)
{
    if (ina) i2c_master_bus_rm_device(ina);
    i2c_device_config_t dc = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = INA_ADDR, .scl_speed_hz = hz };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dc, &ina));
}

/* ================= 1. Hen gio ================= */
#define N1 50
static int64_t t1[N1 + 1];
static volatile int n1;
static void t1_cb(void *a) { xTaskNotifyGive(h_main); }
static void in1(const char *ten)
{
    double tong = (t1[N1] - t1[0]) / 1000.0;
    printf("%s,%.2f,%.1f,%.1f\n", ten, tong / N1, tong - 100.0 * N1, (tong / N1 - 100.0) * 18000 / 1000);
}
static void bai1(void)
{
    printf("#1 chu ky mong muon 100 ms, moi chu ky xu ly 20 ms, %d chu ky\ncach,chu_ky_tb_ms,troi_sau_5s_ms,suy_ra_troi_sau_30phut_s\n", N1);
    vTaskDelay(1);
    for (int i = 0; i <= N1; i++) { t1[i] = esp_timer_get_time(); esp_rom_delay_us(20000); vTaskDelay(pdMS_TO_TICKS(100)); }
    in1("KHONG_DUNG_moc (vTaskDelay)");
    TickType_t moc = xTaskGetTickCount();
    for (int i = 0; i <= N1; i++) { vTaskDelayUntil(&moc, pdMS_TO_TICKS(100)); t1[i] = esp_timer_get_time(); esp_rom_delay_us(20000); }
    in1("CO_DUNG_moc (vTaskDelayUntil)");
    esp_timer_handle_t h; esp_timer_create_args_t a = { .callback = t1_cb, .name = "b1" };
    esp_timer_create(&a, &h); ulTaskNotifyTake(pdTRUE, 0); esp_timer_start_periodic(h, 100000);
    for (int i = 0; i <= N1; i++) { ulTaskNotifyTake(pdFALSE, portMAX_DELAY); t1[i] = esp_timer_get_time(); esp_rom_delay_us(20000); }
    esp_timer_stop(h); esp_timer_delete(h); ulTaskNotifyTake(pdTRUE, 0);
    in1("CO_DUNG_timer (esp_timer)");
}

/* ================= 2. Cho ban / Blocked ================= */
static volatile uint32_t dem_ranh; static volatile bool chay_nen;
static void task_nen(void *a) { while (chay_nen) dem_ranh++; xSemaphoreGive(s_xong); vTaskDelete(NULL); }
static uint32_t do_ranh(int kieu)              /* 0: cho Blocked, 1: cho bang vong lap */
{
    dem_ranh = 0; chay_nen = true;
    xTaskCreatePinnedToCore(task_nen, "nen", 2048, NULL, 1, NULL, 1);     /* chi chay khi loi 1 ranh */
    int64_t het = esp_timer_get_time() + 2000000;
    if (kieu) while (esp_timer_get_time() < het) { }
    else vTaskDelay(pdMS_TO_TICKS(2000));
    uint32_t c = dem_ranh; chay_nen = false; xSemaphoreTake(s_xong, portMAX_DELAY);
    return c;
}
static void bai2(void)
{
    uint32_t b = do_ranh(0), w = do_ranh(1);
    printf("#2 cho 2 s; task uu tien thap dem duoc bao nhieu vong trong luc cho\ncach,so_vong_task_khac_chay_duoc,CPU_ranh_pct\n");
    printf("KHONG_DUNG_Blocked (vong lap cho),%lu,%.1f\nCO_DUNG_Blocked (vTaskDelay),%lu,100.0\n",
           (unsigned long)w, b ? 100.0 * w / b : 0.0, (unsigned long)b);
}

/* ================= phan chung cho 3, 5, 6, 7: lay mau theo ALERT ================= */
static volatile int64_t g_t; static volatile uint32_t g_cnt; static volatile TaskHandle_t h_mau;
static void alert_isr(void *a)
{
    g_t = esp_timer_get_time(); g_cnt++;
    BaseType_t hp = pdFALSE;
    if (h_mau) vTaskNotifyGiveFromISR(h_mau, &hp);
    if (hp) portYIELD_FROM_ISR();
}
typedef struct { int64_t t; int16_t raw; } mau_t;
typedef struct { int n, loi, q_day; double tong, tong2, dmax; int64_t dau, truoc; } tk_t;
static void tk_them(tk_t *k, int64_t t)
{
    if (k->n) { double d = t - k->truoc; k->tong += d; k->tong2 += d * d; if (d > k->dmax) k->dmax = d; } else k->dau = t;
    k->truoc = t; k->n++;
}
static void in_tk(const char *ten, const tk_t *k)
{
    if (k->n < 3) { printf("%s,KHONG CO MAU (kiem tra INA226 va day ALERT)\n", ten); return; }
    double m = k->tong / (k->n - 1), sd = sqrt(fabs(k->tong2 / (k->n - 1) - m * m));
    double cs = (k->truoc - k->dau) / T_MAU + 1; int mat = (int)lround(cs) - k->n; if (mat < 0) mat = 0;
    printf("%s,%d,%d,%.1f,%.0f,%.0f,%.0f,%d\n", ten, k->n, mat, 100.0 * mat / cs, m, sd, k->dmax, k->loi + k->q_day);
}
#define COT "cach,mau_lay_duoc,mau_mat,mat_pct,khoang_tb_us,do_rung_us,khoang_max_us,loi\n"
static void bat_dau_ina(void) { uint16_t v; ina_write(0x00, 0x4125); ina_write(0x06, 0x0400); ina_read(0x06, &v); }
static int64_t T_CHAY = 4000000;

/* ----- lay mau theo ngat; kieu: 0 thuong, 1 ghi thang va bi nghen, 2 day vao hang doi ----- */
static QueueHandle_t q; static tk_t g_tk; static volatile int g_kieu;
static void task_mau(void *a)
{
    uint16_t raw = 0, me; tk_t k = { 0 };
    h_mau = xTaskGetCurrentTaskHandle();
    bat_dau_ina(); gpio_intr_enable(PIN_ALERT); ina_read(0x06, &me);
    int64_t het = esp_timer_get_time() + T_CHAY, nghen = esp_timer_get_time() + 500000;
    while (esp_timer_get_time() < het) {
        if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100))) { ina_read(0x06, &me); continue; }
        int64_t t = g_t;
        if (ina_read(0x01, &raw) != ESP_OK) k.loi++;
        if (ina_read(0x06, &me) != ESP_OK) k.loi++;
        tk_them(&k, t);
        if (g_kieu == 1 && t > nghen) { vTaskDelay(pdMS_TO_TICKS(50)); nghen += 500000; }   /* gia lap UART nghen 50 ms */
        if (g_kieu == 2) { mau_t m = { t, (int16_t)raw }; if (xQueueSend(q, &m, 0) != pdTRUE) k.q_day++; }
    }
    gpio_intr_disable(PIN_ALERT); h_mau = NULL; g_tk = k;
    xSemaphoreGive(s_xong); vTaskDelete(NULL);
}
static void chay_mau(const char *ten, int kieu, int uu_tien)
{
    g_kieu = kieu;
    xTaskCreatePinnedToCore(task_mau, "mau", 4096, NULL, uu_tien, NULL, 1);
    xSemaphoreTake(s_xong, portMAX_DELAY); vTaskDelay(2);
    in_tk(ten, &g_tk);
}

/* ================= 3. Hoi vong / ngat ================= */
static void bai3(void)
{
    printf("#3 lay mau 4 s o cau hinh 0x4125\n" COT);
    uint16_t me, raw; tk_t k = { 0 }; uint32_t hoi = 0;
    bat_dau_ina();
    int64_t het = esp_timer_get_time() + T_CHAY;
    while (esp_timer_get_time() < het) {
        hoi++;
        if (ina_read(0x06, &me) != ESP_OK) { k.loi++; vTaskDelay(1); continue; }
        if (!(me & 8)) { vTaskDelay(1); continue; }
        if (ina_read(0x01, &raw) != ESP_OK) k.loi++;
        tk_them(&k, esp_timer_get_time());
        vTaskDelay(1);
    }
    in_tk("KHONG_DUNG_ngat (hoi vong 1 ms)", &k);
    printf("#3 hoi vong: %lu lan hoi cho %d mau\n", (unsigned long)hoi, k.n);
    chay_mau("CO_DUNG_ngat (ALERT)", 0, 20);
}

/* ================= 4. ISR dai / ngan ================= */
static volatile uint32_t c4; static volatile int isr_us;
static void isr4(void *a) { c4++; if (isr_us) esp_rom_delay_us(isr_us); }
static void phat4(void *a)
{
    for (int k = 0; k < 20; k++) {
        for (int i = 0; i < 10; i++) {
            REG_WRITE(GPIO_OUT_W1TS_REG, 1u << PIN_OUT); esp_rom_delay_us(20); REG_WRITE(GPIO_OUT_W1TC_REG, 1u << PIN_OUT);
            esp_rom_delay_us(480);
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    xSemaphoreGive(s_xong); vTaskDelete(NULL);
}
static void bai4(void)
{
    printf("#4 phat 200 xung, cach nhau 0,5 ms, theo tung cum 10 xung\ncach,xung_dem_duoc,bo_sot\n");
    gpio_config_t g = { .pin_bit_mask = 1ULL << PIN_OUT, .mode = GPIO_MODE_INPUT_OUTPUT, .intr_type = GPIO_INTR_POSEDGE };
    gpio_config(&g); gpio_set_level(PIN_OUT, 0);
    gpio_isr_handler_add(PIN_OUT, isr4, NULL);
    const int us[] = { 1200, 0 };
    for (int i = 0; i < 2; i++) {
        c4 = 0; isr_us = us[i];
        xTaskCreatePinnedToCore(phat4, "phat", 3072, NULL, 10, NULL, 0);
        xSemaphoreTake(s_xong, portMAX_DELAY); vTaskDelay(5);
        printf("%s,%lu,%ld\n", i ? "CO_DUNG_ISR_ngan (chi dem)" : "KHONG_DUNG_ISR_ngan (xu ly 1,2 ms trong ISR)", (unsigned long)c4, 200L - (long)c4);
    }
    gpio_isr_handler_remove(PIN_OUT); gpio_set_intr_type(PIN_OUT, GPIO_INTR_DISABLE);
}

/* ================= 5. Hang doi ================= */
static volatile int n_ghi; static volatile bool chay_ghi; static volatile int q_max;
static void task_ghi(void *a)
{
    mau_t m; int64_t nghen = esp_timer_get_time() + 500000;
    while (chay_ghi || uxQueueMessagesWaiting(q)) {
        if (xQueueReceive(q, &m, pdMS_TO_TICKS(20)) == pdTRUE) n_ghi++;
        if (esp_timer_get_time() > nghen) {
            vTaskDelay(pdMS_TO_TICKS(50)); nghen += 500000;
            int w = uxQueueMessagesWaiting(q); if (w > q_max) q_max = w;
        }
    }
    xSemaphoreGive(s_xong); vTaskDelete(NULL);
}
static void bai5(void)
{
    printf("#5 duong ghi bi nghen 50 ms moi 0,5 s (gia lap), lay mau 4 s\n" COT);
    chay_mau("KHONG_DUNG_hang_doi (task lay mau tu ghi)", 1, 20);
    xQueueReset(q); n_ghi = 0; q_max = 0; chay_ghi = true;
    xTaskCreatePinnedToCore(task_ghi, "ghi", 3072, NULL, 10, NULL, 0);
    chay_mau("CO_DUNG_hang_doi (task ghi rieng)", 2, 20);
    chay_ghi = false; xSemaphoreTake(s_xong, portMAX_DELAY);
    printf("#5 hang doi dai nhat %d mau, task ghi nhan du %d mau\n", q_max, n_ghi);
}

/* ================= 6. Muc uu tien ================= */
static volatile bool chay_chiem;
static void task_chiem(void *a) { while (chay_chiem) { esp_rom_delay_us(5000); vTaskDelay(pdMS_TO_TICKS(5)); } xSemaphoreGive(s_xong); vTaskDelete(NULL); }
static void bai6(void)
{
    printf("#6 co mot task khac (uu tien 5) chiem loi 1 trong 5 ms, nghi 5 ms\n" COT);
    const char *ten[] = { "KHONG_DUNG_uu_tien_cao (uu tien 2)", "CO_DUNG_uu_tien_cao (uu tien 20)" }; const int ut[] = { 2, 20 };
    for (int i = 0; i < 2; i++) {
        chay_chiem = true; g_kieu = 0;
        xTaskCreatePinnedToCore(task_chiem, "chiem", 2048, NULL, 5, NULL, 1);
        xTaskCreatePinnedToCore(task_mau, "mau", 4096, NULL, ut[i], NULL, 1);
        vTaskDelay(pdMS_TO_TICKS(T_CHAY / 1000 + 300));
        chay_chiem = false;
        xSemaphoreTake(s_xong, portMAX_DELAY); xSemaphoreTake(s_xong, portMAX_DELAY);
        in_tk(ten[i], &g_tk);
    }
}

/* ================= 7. Toc do I2C ================= */
static void bai7(void)
{
    printf("#7 lay mau lien tuc 4 s, moi mau doc hai thanh ghi\n" COT);
    i2c_speed(100000); chay_mau("KHONG_DUNG_I2C_nhanh (100 kHz)", 0, 20);
    i2c_speed(400000); chay_mau("CO_DUNG_I2C_nhanh (400 kHz)", 0, 20);
}

/* ================= 8. Xung 200 us ================= */
static volatile int64_t t_len, w_min, w_max, w_tong; static volatile int w_n;
static void isr8(void *a)
{
    int64_t t = esp_timer_get_time();
    if (gpio_get_level(PIN_OUT)) { t_len = t; return; }
    if (!t_len) return;
    int64_t w = t - t_len; t_len = 0; w_tong += w; w_n++;
    if (w < w_min) w_min = w;
    if (w > w_max) w_max = w;
}
static void in8(const char *ten, const char *cpu)
{
    int n = w_n;
    printf("%s,%d,%.0f,%lld,%lld,%s\n", ten, n, n ? (double)w_tong / n : 0.0, n ? (long long)w_min : 0, n ? (long long)w_max : 0, cpu);
}
static void xoa8(void) { t_len = 0; w_min = 1 << 30; w_max = 0; w_tong = 0; w_n = 0; }
static void bai8(void)
{
    printf("#8 yeu cau xung rong 200 us, chu ky 20 ms, 50 xung\ncach,so_xung,rong_tb_us,rong_min_us,rong_max_us,CPU_trong_luc_phat\n");
    gpio_config_t g = { .pin_bit_mask = 1ULL << PIN_OUT, .mode = GPIO_MODE_INPUT_OUTPUT, .intr_type = GPIO_INTR_ANYEDGE };
    gpio_config(&g); gpio_set_level(PIN_OUT, 0);
    gpio_isr_handler_add(PIN_OUT, isr8, NULL);
    xoa8();
    for (int i = 0; i < 50; i++) { gpio_set_level(PIN_OUT, 1); vTaskDelay(1); gpio_set_level(PIN_OUT, 0); vTaskDelay(pdMS_TO_TICKS(19)); }
    in8("KHONG_DUNG_LEDC (vTaskDelay 1 tick)", "ranh");
    xoa8();
    for (int i = 0; i < 50; i++) { gpio_set_level(PIN_OUT, 1); esp_rom_delay_us(200); gpio_set_level(PIN_OUT, 0); vTaskDelay(pdMS_TO_TICKS(20)); }
    in8("KHONG_DUNG_LEDC (vong lap cho)", "ban");
    xoa8();
    ledc_timer_config_t lt = { .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_13_BIT, .timer_num = LEDC_TIMER_0, .freq_hz = 50, .clk_cfg = LEDC_AUTO_CLK };
    ledc_timer_config(&lt);
    ledc_channel_config_t lc = { .gpio_num = PIN_OUT, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0, .duty = 81, .hpoint = 0 };
    ledc_channel_config(&lc);
    PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[PIN_OUT]);                          /* LEDC phat ra, van doc lai duoc chan */
    vTaskDelay(pdMS_TO_TICKS(1010));
    ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    in8("CO_DUNG_LEDC (duty 81/8192)", "ranh");
    gpio_isr_handler_remove(PIN_OUT); gpio_reset_pin(PIN_OUT);
}

/* ================= 9. Bien dung chung ================= */
#define N9 200000
static volatile uint32_t chung; static volatile bool co_khoa; static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static void task_cong(void *a)
{
    for (int i = 0; i < N9; i++) {
        if (co_khoa) { portENTER_CRITICAL(&mux); chung++; portEXIT_CRITICAL(&mux); } else chung++;
    }
    xSemaphoreGive(s_xong); vTaskDelete(NULL);
}
static void bai9(void)
{
    printf("#9 hai loi, moi loi cong %d lan vao mot bien; dung phai la %d\ncach,ket_qua,thieu\n", N9, 2 * N9);
    for (int k = 0; k < 2; k++) {
        chung = 0; co_khoa = k;
        xTaskCreatePinnedToCore(task_cong, "c0", 2048, NULL, 3, NULL, 0);
        xTaskCreatePinnedToCore(task_cong, "c1", 2048, NULL, 3, NULL, 1);
        xSemaphoreTake(s_xong, portMAX_DELAY); xSemaphoreTake(s_xong, portMAX_DELAY);
        printf("%s,%lu,%ld\n", k ? "CO_DUNG_khoa (critical section)" : "KHONG_DUNG_khoa", (unsigned long)chung, 2L * N9 - (long)chung);
    }
}

/* ================= 0. Nut nhan ================= */
static volatile uint32_t c_tho; static volatile int64_t t_canh;
static void isr_nut(void *a) { c_tho++; t_canh = esp_timer_get_time(); }
static void bai0(void)
{
    printf("#0 nhan nut BOOT dung 10 lan trong 15 s, nhan dut khoat\n");
    c_tho = 0; t_canh = 0; int hop_le = 0;
    gpio_intr_enable(PIN_BTN);
    int64_t het = esp_timer_get_time() + 15000000;
    while (esp_timer_get_time() < het) {
        if (t_canh) {                                     /* cho 30 ms roi doc lai muc chan */
            vTaskDelay(pdMS_TO_TICKS(30)); t_canh = 0;
            if (gpio_get_level(PIN_BTN) == 0) {
                hop_le++;
                while (gpio_get_level(PIN_BTN) == 0) vTaskDelay(pdMS_TO_TICKS(5));
                vTaskDelay(pdMS_TO_TICKS(30)); t_canh = 0;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    gpio_intr_disable(PIN_BTN);
    printf("cach,so_lan_dem,dung_phai_la\nKHONG_DUNG_chong_rung (dem moi canh xuong),%lu,10\nCO_DUNG_chong_rung (30 ms),%d,10\n", (unsigned long)c_tho, hop_le);
}

/* ================= b. Chi delay / chi timer / chi ngat / ngat va timer =================
 * Chan ALERT luon duoc ghi gio de lam chung, ke ca khi cach do khong dung ngat de doc.
 * Doc 0x01 (gia tri) roi 0x06 (co CVRF, bit 3): co = 0 nghia la chua co mau moi, tuc la doc trung mau cu.
 * Hai cach cuoi co gia lap mot lan loi I2C o mau thu 1500: bo qua lenh doc 0x06 nen ALERT khong duoc xoa. */
enum { B_DELAY, B_TIMER, B_NGAT, B_CA_HAI };
static volatile TaskHandle_t h_bt;
static void b_timer_cb(void *a) { if (h_bt) xTaskNotifyGive(h_bt); }
static int64_t doc_g_t(void) { int64_t x, y; do { x = g_t; y = g_t; } while (x != y); return x; }
typedef struct { int doc, moi, trung, phuc_hoi; double tre, tre_max; int64_t cuoi, t_chay; } kb_t;
static kb_t g_kb;
static void task_b(void *arg)
{
    int kieu = (int)arg; uint16_t raw, me = 0; kb_t k = { 0 };
    esp_timer_handle_t h = NULL;
    bat_dau_ina(); g_t = 0; ina_read(0x06, &me);
    h_mau = (kieu >= B_NGAT) ? xTaskGetCurrentTaskHandle() : NULL;
    h_bt = (kieu == B_TIMER) ? xTaskGetCurrentTaskHandle() : NULL;
    gpio_intr_enable(PIN_ALERT); ina_read(0x06, &me);
    if (kieu == B_TIMER) {
        esp_timer_create_args_t a = { .callback = b_timer_cb, .name = "b" };
        ESP_ERROR_CHECK(esp_timer_create(&a, &h)); ESP_ERROR_CHECK(esp_timer_start_periodic(h, 1100));
    }
    int64_t bd = esp_timer_get_time(), het = bd + T_CHAY;
    k.cuoi = bd;
    while (esp_timer_get_time() < het) {
        if (kieu == B_DELAY) esp_rom_delay_us(1000);
        else {
            TickType_t cho = (kieu == B_CA_HAI) ? pdMS_TO_TICKS(20) : pdMS_TO_TICKS((het - esp_timer_get_time()) / 1000 + 1);
            if (!ulTaskNotifyTake(pdTRUE, cho)) {
                if (kieu != B_CA_HAI) break;                          /* cho mai khong co canh nao nua */
                k.phuc_hoi++; ina_write(0x00, 0x4125); ina_write(0x06, 0x0400); ina_read(0x06, &me); continue;
            }
        }
        int64_t t = esp_timer_get_time(), ta = doc_g_t();
        if (ina_read(0x01, &raw) != ESP_OK) continue;
        k.doc++;
        if (kieu >= B_NGAT && k.doc == 1500) { k.moi++; k.cuoi = t; continue; }   /* gia lap loi: khong doc 0x06 */
        if (ina_read(0x06, &me) != ESP_OK) continue;
        if (!(me & 8)) { k.trung++; continue; }
        k.moi++; k.cuoi = t;
        if (ta) { double d = t - ta; k.tre += d; if (d > k.tre_max) k.tre_max = d; }
    }
    if (h) { esp_timer_stop(h); esp_timer_delete(h); }
    k.t_chay = esp_timer_get_time() - bd; k.cuoi = bd + k.t_chay - k.cuoi;
    gpio_intr_disable(PIN_ALERT); h_mau = NULL; h_bt = NULL; g_kb = k;
    xSemaphoreGive(s_xong); vTaskDelete(NULL);
}
static void bai_b(void)
{
    const char *ten[] = { "CHI_DELAY (cho 1000 us roi doc)", "CHI_TIMER (esp_timer 1100 us)",
                          "CHI_NGAT (co 1 lan loi I2C)", "NGAT_VA_TIMER (co 1 lan loi I2C)" };
    printf("#b lay mau 4 s, cau hinh 0x4125, mau that ra moi %.0f us\n"
           "cach,so_lan_doc,mau_moi,doc_trung,mau_mat,mat_pct,tre_tu_ALERT_tb_us,tre_max_us,im_lang_cuoi_ms,lan_phuc_hoi\n", T_MAU);
    for (int i = 0; i < 4; i++) {
        xTaskCreatePinnedToCore(task_b, "b", 4096, (void *)i, 14, NULL, 1);
        xSemaphoreTake(s_xong, portMAX_DELAY); vTaskDelay(2);
        const kb_t *k = &g_kb;
        double co = k->t_chay / T_MAU; int mat = (int)lround(co) - k->moi; if (mat < 0) mat = 0;
        printf("%s,%d,%d,%d,%d,%.1f,%.0f,%.0f,%.0f,%d\n", ten[i], k->doc, k->moi, k->trung, mat, 100.0 * mat / co,
               k->moi ? k->tre / k->moi : 0.0, k->tre_max, k->cuoi / 1000.0, k->phuc_hoi);
    }
}

static void menu(void) { printf("\n#MENU 1 hen gio | 2 cho ban | 3 hoi vong | 4 ISR | 5 hang doi | 6 uu tien | 7 I2C | 8 xung | 9 khoa | 0 nut | b bon cach lay mau | a tat ca 1-9\n"); }
static void main_task(void *arg)
{
    h_main = xTaskGetCurrentTaskHandle();
    gpio_config_t ga = { .pin_bit_mask = 1ULL << PIN_ALERT, .mode = GPIO_MODE_INPUT, .pull_up_en = 1, .intr_type = GPIO_INTR_NEGEDGE };
    gpio_config_t gb = { .pin_bit_mask = 1ULL << PIN_BTN, .mode = GPIO_MODE_INPUT, .pull_up_en = 1, .intr_type = GPIO_INTR_NEGEDGE };
    gpio_config(&ga); gpio_config(&gb);
    gpio_install_isr_service(0);                          /* goi tu loi 1 nen ngat GPIO chay tren loi 1 */
    gpio_isr_handler_add(PIN_ALERT, alert_isr, NULL); gpio_intr_disable(PIN_ALERT);
    gpio_isr_handler_add(PIN_BTN, isr_nut, NULL);     gpio_intr_disable(PIN_BTN);
    void (*bai[10])(void) = { bai0, bai1, bai2, bai3, bai4, bai5, bai6, bai7, bai8, bai9 };
    printf("#BOOT test_khong_dung, tick %d Hz\n", configTICK_RATE_HZ);
    menu();
    while (1) {
        uint8_t c;
        if (uart_read_bytes(UART_NUM_0, &c, 1, pdMS_TO_TICKS(200)) != 1) continue;
        if (c == 'a') { for (int i = 1; i <= 9; i++) { printf("\n#BAT_DAU %d\n", i); bai[i](); printf("#XONG %d\n", i); } menu(); }
        else if (c == 'b') { printf("\n#BAT_DAU b\n"); bai_b(); printf("#XONG b\n"); menu(); }
        else if (c >= '0' && c <= '9') { printf("\n#BAT_DAU %c\n", c); bai[c - '0'](); printf("#XONG %c\n", c); menu(); }
    }
}

void app_main(void)
{
    uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0);
    s_xong = xSemaphoreCreateCounting(4, 0);
    q = xQueueCreate(1024, sizeof(mau_t));
    i2c_master_bus_config_t bc = { .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));
    i2c_speed(400000);
    xTaskCreatePinnedToCore(main_task, "test", 8192, NULL, 15, NULL, 1);
}
