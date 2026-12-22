/*
 * logger_test - firmware chay cac bai test phan cung cua IoT-1
 * Nap cho: U1 (kit Logger). Can: INA226 noi nhu so do. KHONG dung de do chinh thuc.
 * Mo "idf.py monitor" (115200), go mot phim de chay bai test, ket qua in ra dang CSV.
 *
 *  1  Thanh ghi INA226: ID, gia tri mac dinh, ghi/doc lai, co CVRF
 *  2  Tan so lay mau o cau hinh dang dung 0x4125 (10 000 mau)
 *  3  Quet thoi gian chuyen doi 8,244 ms -> 140 us: tan so, mat mau, nhieu
 *  4  Cung nhip xuat ~1,1-1,3 ms nhung khac cach trung binh (AVG)
 *  5  Co tinh doc tre: ALERT co bao duoc mau bi mat khong
 *  6  I2C 100 / 200 / 400 kHz: thoi gian mot lan doc, so lan loi
 *  7  Do dai rung nut BOOT, tinh so lan dem sai theo tung muc chong rung
 *  8  Do chinh xac cua vTaskDelay, vTaskDelayUntil, esp_timer, esp_rom_delay_us
 *  9  Xung ngan nhat ma ngat GPIO con bat du 2 canh (noi day GPIO18 -> GPIO19, rut day GW_RX)
 *  0  gpio_set_level() so voi ghi thang thanh ghi W1TS/W1TC, dem bang CCOUNT
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "esp_cpu.h"
#include "esp_rom_sys.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"

#define PIN_SDA 21
#define PIN_SCL 22
#define PIN_ALERT 27
#define PIN_BTN 0
#define PIN_OUT 18
#define PIN_IN 19
#define INA_ADDR 0x40
#define N_MAX 10000
#define EDGE_MAX 2000

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t ina;
static TaskHandle_t h_main;
static volatile int64_t g_t;
static volatile uint32_t g_cnt;
static int32_t dt_buf[N_MAX];
static int16_t raw_buf[N_MAX];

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
static const char *kq(bool ok) { return ok ? "DAT" : "KHONG DAT"; }

static void alert_isr(void *a)
{
    g_t = esp_timer_get_time();
    g_cnt++;
    BaseType_t hp = pdFALSE;
    vTaskNotifyGiveFromISR(h_main, &hp);
    if (hp) portYIELD_FROM_ISR();
}

/* Thu n mau o cau hinh cfg giong cach lam cua logger v1.0 (ISR lay moc, task doc I2C).
 * late_us: co tinh cho them truoc khi doc. Tra ve so khoang thu duoc, -1 neu khong co ALERT. */
static int thu_mau(uint16_t cfg, int n, int late_us, uint32_t *n_err, double *us_doc)
{
    uint16_t v;
    int64_t t_prev = 0, t_doc = 0;
    int k = 0; *n_err = 0;
    ina_write(0x00, cfg);
    ina_write(0x06, 0x0400);
    gpio_intr_enable(PIN_ALERT);
    ulTaskNotifyTake(pdTRUE, 0);
    ina_read(0x06, &v);                                  /* xoa co cu */
    for (int i = 0; i < n + 5; i++) {
        if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(300))) { gpio_intr_disable(PIN_ALERT); return k ? k : -1; }
        int64_t t = g_t;
        if (late_us) esp_rom_delay_us(late_us);
        uint16_t raw = 0;
        int64_t a = esp_timer_get_time();
        if (ina_read(0x01, &raw) != ESP_OK) (*n_err)++;
        if (ina_read(0x06, &v) != ESP_OK) (*n_err)++;
        t_doc += esp_timer_get_time() - a;
        if (i >= 5) { dt_buf[k] = (int32_t)(t - t_prev); raw_buf[k] = (int16_t)raw; k++; }   /* bo 5 mau dau */
        t_prev = t;
    }
    gpio_intr_disable(PIN_ALERT);
    *us_doc = (double)t_doc / (n + 5);
    return k;
}

static int cmp32(const void *a, const void *b) { int32_t x = *(const int32_t *)a, y = *(const int32_t *)b; return (x > y) - (x < y); }

/* Ti le dong ho INA226 so voi danh dinh (datasheet: chu ky co the dai hon toi 10 %), do o cac muc cham. */
static double g_ti_le = 1.0;

/* In mot dong CSV. T_dd: chu ky danh dinh. Mau mat = so chu ky thuc nam giua hai lan doc, tru 1.
 * Khong dung trung vi lam chu ky chuan, vi khi doc khong kip thi trung vi cung thanh 2T. */
static void thong_ke(const char *ten, double T_dd, int n, uint32_t err, double us_doc)
{
    static int32_t s[N_MAX];
    memcpy(s, dt_buf, n * sizeof s[0]);
    qsort(s, n, sizeof s[0], cmp32);
    double med = s[n / 2], sum = 0, m = 0, var = 0, tv = 0;
    if (T_dd >= 1000 && fabs(med / T_dd - 1) < 0.15) g_ti_le = med / T_dd;
    double T = T_dd * g_ti_le;
    int mat = 0, ngan = 0, nr = 0; int16_t rmin = 32767, rmax = -32768;
    for (int i = 0; i < n; i++) {
        sum += dt_buf[i];
        if (dt_buf[i] > 1.5 * T) mat += (int)lround(dt_buf[i] / T) - 1;
        else { tv += (dt_buf[i] - T) * (dt_buf[i] - T); nr++; }
        if (dt_buf[i] < 0.5 * T) ngan++;
        m += raw_buf[i];
        if (raw_buf[i] < rmin) rmin = raw_buf[i];
        if (raw_buf[i] > rmax) rmax = raw_buf[i];
    }
    m /= n;
    for (int i = 0; i < n; i++) var += (raw_buf[i] - m) * (raw_buf[i] - m);
    double sd = sqrt(var / (n - 1));
    printf("%s,%d,%.1f,%.1f,%.1f,%ld,%ld,%d,%d,%.0f,%.3f,%.4f,%.1f,%d,%lu\n", ten, n, med, 1e6 * n / sum,
           sqrt(tv / (nr ? nr : 1)), (long)s[0], (long)s[n - 1], mat, ngan, us_doc,
           m * 0.025, sd * 0.025, (rmax - rmin) * 25.0, rmax - rmin, (unsigned long)err);
}
#define COT "n,T_trungvi_us,f_thuc_Hz,jitter_us,dt_min_us,dt_max_us,mau_mat,khoang_ngan,doc_I2C_us,I_tb_mA,nhieu_sigma_mA,dinh_dinh_uA,dinh_dinh_LSB,loi_I2C\n"

static const double CT_US[8] = { 140, 204, 332, 588, 1100, 2116, 4156, 8244 };
static uint16_t cfg_of(int avg, int ct) { return 0x4000 | (avg << 9) | (4 << 6) | (ct << 3) | 5; }

static void t1_thanh_ghi(void)
{
    uint16_t man = 0, die = 0, def = 0, rb = 0, me1 = 0, me2 = 0;
    ina_read(0xFE, &man); ina_read(0xFF, &die);
    ina_write(0x00, 0x8000); vTaskDelay(2); ina_read(0x00, &def);
    ina_write(0x00, 0x4125); ina_read(0x00, &rb);
    printf("#T1 ID hang 0x%04X (0x5449), ID chip 0x%04X (0x2260): %s\n", man, die, kq(man == 0x5449 && die == 0x2260));
    printf("#T1 Cau hinh sau reset 0x%04X (0x4127): %s\n", def, kq(def == 0x4127));
    printf("#T1 Ghi 0x4125 doc lai 0x%04X: %s\n", rb, kq(rb == 0x4125));
    vTaskDelay(pdMS_TO_TICKS(5));
    ina_read(0x06, &me1); ina_read(0x06, &me2);
    printf("#T1 CVRF lan doc 1 = %d (1), doc ngay lan 2 = %d (0): %s\n", (me1 >> 3) & 1, (me2 >> 3) & 1,
           kq((me1 & 8) && !(me2 & 8)));
}

static void t2_tan_so(void)
{
    uint32_t err; double us;
    printf("#T2 dang thu 10000 mau (~11 s)\n");
    int n = thu_mau(0x4125, 10000, 0, &err, &us);
    if (n < 10) { printf("#T2 khong co canh ALERT: KHONG DAT\n"); return; }
    printf("cau_hinh," COT); thong_ke("0x4125", 1100, n, err, us);
}

static void t3_quet_ct(void)
{
    printf("#T3 giu tai co dinh (dien tro) trong suot bai nay\ncau_hinh," COT);
    for (int ct = 7; ct >= 0; ct--) {
        uint32_t err; double us; char ten[32];
        int n = thu_mau(cfg_of(0, ct), ct >= 6 ? 1000 : 5000, 0, &err, &us);
        snprintf(ten, sizeof ten, "CT%.0fus", CT_US[ct]);
        if (n < 10) printf("%s,khong du mau\n", ten); else thong_ke(ten, CT_US[ct], n, err, us);
    }
}

static void t4_avg(void)
{
    printf("#T4 cung nhip xuat, khac cach trung binh\ncau_hinh," COT);
    const struct { const char *ten; int avg, ct; } c[] = { { "1x1100", 0, 4 }, { "4x332", 1, 2 }, { "4x204", 1, 1 }, { "4x140", 1, 0 }, { "4x1100", 1, 4 } };
    for (int i = 0; i < 5; i++) {
        uint32_t err; double us;
        int n = thu_mau(cfg_of(c[i].avg, c[i].ct), 3000, 0, &err, &us);
        if (n < 10) printf("%s,khong du mau\n", c[i].ten); else thong_ke(c[i].ten, (c[i].avg ? 4 : 1) * CT_US[c[i].ct], n, err, us);
    }
}

static void t5_doc_tre(void)
{
    const int late[] = { 0, 300, 600, 900, 1200, 2500 };
    printf("#T5 cau hinh 0x4125, T = 1100 us danh dinh\ntre_us,canh_ALERT,thoi_gian_us,so_cua_so_uoc_tinh,mau_mat\n");
    for (int i = 0; i < 6; i++) {
        uint32_t err; double us;
        uint32_t c0 = g_cnt;
        int n = thu_mau(0x4125, 1000, late[i], &err, &us);
        uint32_t canh = g_cnt - c0;
        if (n < 10) { printf("%d,khong du mau\n", late[i]); continue; }
        double sum = 0; for (int k = 0; k < n; k++) sum += dt_buf[k];
        static double T0 = 1100;
        if (i == 0) T0 = sum / n;                         /* chu ky that cua chinh con INA226 nay */
        double cs = sum / T0;
        printf("%d,%lu,%.0f,%.0f,%.0f\n", late[i], (unsigned long)canh, sum, cs, cs - n);
    }
    printf("#T5 neu mau_mat > 0 ma canh_ALERT van ~1005: dem canh ALERT khong phat hien duoc mau bi ghi de\n");
}

static void t6_i2c(void)
{
    const uint32_t hz[] = { 100000, 200000, 400000 };
    printf("scl_Hz,so_lan_doc,loi_truyen,sai_gia_tri,us_moi_lan_doc\n");
    for (int i = 0; i < 3; i++) {
        i2c_speed(hz[i]);
        uint32_t loi = 0, sai = 0; int64_t a = esp_timer_get_time();
        for (int k = 0; k < 10000; k++) {
            uint16_t v = 0;
            if (ina_read(0xFE, &v) != ESP_OK) loi++; else if (v != 0x5449) sai++;
            if (k % 500 == 499) vTaskDelay(1);
        }
        printf("%lu,10000,%lu,%lu,%.1f\n", (unsigned long)hz[i], (unsigned long)loi, (unsigned long)sai,
               (double)(esp_timer_get_time() - a) / 10000);
    }
    i2c_speed(400000);
}

/* ---- nut nhan ---- */
static struct { int64_t t; uint8_t lv; } ed[EDGE_MAX];
static volatile int n_ed;
static void btn_isr(void *a)
{
    if (n_ed < EDGE_MAX) { ed[n_ed].t = esp_timer_get_time(); ed[n_ed].lv = gpio_get_level(PIN_BTN); n_ed++; }
}
static int muc_tai(int64_t t) { int lv = 1; for (int i = 0; i < n_ed && ed[i].t <= t; i++) lv = ed[i].lv; return lv; }
static int dem_nhan(int64_t D)       /* lap lai dung thuat toan v0.1.1 tren cac canh da ghi */
{
    int c = 0; int64_t khoa = -1;
    for (int i = 0; i < n_ed; i++) {
        if (ed[i].lv != 0 || ed[i].t < khoa) continue;
        int64_t t = ed[i].t + D;
        if (muc_tai(t) != 0) { khoa = t; continue; }
        c++;
        int j = i; while (j < n_ed && !(ed[j].t > t && ed[j].lv == 1)) j++;
        khoa = (j < n_ed ? ed[j].t : t) + D;
    }
    return c;
}
static void t7_nut(void)
{
    n_ed = 0;
    printf("#T7 nhan nut BOOT dung 20 lan trong 20 s, moi giay mot lan\n");
    gpio_intr_enable(PIN_BTN); vTaskDelay(pdMS_TO_TICKS(20000)); gpio_intr_disable(PIN_BTN);
    int64_t dai = 0;
    for (int i = 0; i < n_ed;) {                          /* gom cac canh cach nhau < 50 ms thanh mot cum rung */
        int j = i; while (j + 1 < n_ed && ed[j + 1].t - ed[j].t < 50000) j++;
        int64_t r = ed[j].t - ed[i].t; if (r > dai) dai = r;
        i = j + 1;
    }
    printf("#T7 %d canh, cum rung dai nhat %lld us\nchong_rung_ms,so_lan_dem,sai_so_voi_20\n", n_ed, (long long)dai);
    const int D[] = { 0, 1, 2, 5, 10, 15, 20, 30, 50 };
    for (int i = 0; i < 9; i++) { int c = dem_nhan(D[i] * 1000LL); printf("%d,%d,%+d\n", D[i], c, c - 20); }
}

/* ---- delay, timer ---- */
static volatile int64_t tm_t[201]; static volatile int tm_n;
static void tm_cb(void *a) { if (tm_n < 201) tm_t[tm_n++] = esp_timer_get_time(); }
static void in_tre(const char *ten, double yc, const int64_t *t, int n)
{
    double mx = 0;
    for (int i = 1; i <= n; i++) { double e = fabs((double)(t[i] - t[i - 1]) - yc); if (e > mx) mx = e; }
    double tong = t[n] - t[0];
    printf("%s,%.0f,%d,%.2f,%.2f,%.1f\n", ten, yc, n, tong / n, mx, tong - yc * n);
}
static void viec_gia(void) { esp_rom_delay_us(300); }     /* gia lap 0,3 ms xu ly trong moi vong lap */
static void t8_timer(void)
{
    static int64_t t[201]; const int n = 200;
    printf("#T8 tick = %d Hz, moi vong co 300 us xu ly\ncach_tao_tre,yeu_cau_us,n,thuc_te_tb_us,lech_max_us,troi_tich_luy_us\n", configTICK_RATE_HZ);
    const int ms[] = { 1, 5, 10, 30 };
    for (int k = 0; k < 4; k++) {
        vTaskDelay(1);
        for (int i = 0; i <= n; i++) { t[i] = esp_timer_get_time(); viec_gia(); vTaskDelay(pdMS_TO_TICKS(ms[k])); }
        in_tre("vTaskDelay", ms[k] * 1000, t, n);
        TickType_t moc = xTaskGetTickCount();
        for (int i = 0; i <= n; i++) { vTaskDelayUntil(&moc, pdMS_TO_TICKS(ms[k])); t[i] = esp_timer_get_time(); viec_gia(); }
        in_tre("vTaskDelayUntil", ms[k] * 1000, t, n);
        esp_timer_handle_t h; esp_timer_create_args_t a = { .callback = tm_cb, .name = "t8" };
        esp_timer_create(&a, &h); tm_n = 0;
        esp_timer_start_periodic(h, ms[k] * 1000);
        vTaskDelay(pdMS_TO_TICKS(ms[k] * 201 + 100)); esp_timer_stop(h); esp_timer_delete(h);
        for (int i = 0; i <= n; i++) t[i] = tm_t[i];
        in_tre("esp_timer", ms[k] * 1000, t, n);
    }
    const int us[] = { 1, 10, 50, 200 };
    for (int k = 0; k < 4; k++) {
        for (int i = 0; i <= n; i++) { t[i] = esp_timer_get_time(); esp_rom_delay_us(us[k]); }
        in_tre("esp_rom_delay_us", us[k], t, n);
    }
}

/* ---- xung ngan nhat ---- */
static volatile uint32_t c_up, c_dn;
static void in_isr(void *a) { if (gpio_get_level(PIN_IN)) c_up++; else c_dn++; }
static SemaphoreHandle_t s_done;
static volatile int g_w;
static void phat_task(void *a)
{
    for (int i = 0; i < 1000; i++) {
        portDISABLE_INTERRUPTS();
        REG_WRITE(GPIO_OUT_W1TS_REG, 1u << PIN_OUT); esp_rom_delay_us(g_w); REG_WRITE(GPIO_OUT_W1TC_REG, 1u << PIN_OUT);
        portENABLE_INTERRUPTS();
        esp_rom_delay_us(200);
        if (i % 100 == 99) vTaskDelay(1);
    }
    xSemaphoreGive(s_done); vTaskDelete(NULL);
}
static void t9_xung(void)
{
    const int w[] = { 100, 50, 20, 10, 5, 3, 2, 1 };
    printf("#T9 1000 xung moi muc, ngat chay tren core 1, phat tren core 0\nrong_xung_us,canh_len,canh_xuong,ket_qua\n");
    gpio_intr_enable(PIN_IN);
    for (int i = 0; i < 8; i++) {
        c_up = c_dn = 0; g_w = w[i];
        xTaskCreatePinnedToCore(phat_task, "phat", 3072, NULL, 10, NULL, 0);
        xSemaphoreTake(s_done, portMAX_DELAY); vTaskDelay(2);
        printf("%d,%lu,%lu,%s\n", w[i], (unsigned long)c_up, (unsigned long)c_dn, kq(c_up == 1000 && c_dn == 1000));
    }
    gpio_intr_disable(PIN_IN);
}

static void t0_thanh_ghi_gpio(void)
{
    uint32_t a, b, c, rong; const int n = 1000;
    portDISABLE_INTERRUPTS();
    a = esp_cpu_get_cycle_count();
    for (int i = 0; i < n; i++) { __asm__ __volatile__("nop"); }
    rong = esp_cpu_get_cycle_count() - a;
    a = esp_cpu_get_cycle_count();
    for (int i = 0; i < n; i++) gpio_set_level(PIN_OUT, i & 1);
    b = esp_cpu_get_cycle_count() - a;
    a = esp_cpu_get_cycle_count();
    for (int i = 0; i < n; i++) REG_WRITE((i & 1) ? GPIO_OUT_W1TS_REG : GPIO_OUT_W1TC_REG, 1u << PIN_OUT);
    c = esp_cpu_get_cycle_count() - a;
    portENABLE_INTERRUPTS();
    REG_WRITE(GPIO_OUT_W1TS_REG, 1u << PIN_OUT); int m1 = (REG_READ(GPIO_OUT_REG) >> PIN_OUT) & 1;
    REG_WRITE(GPIO_OUT_W1TC_REG, 1u << PIN_OUT); int m0 = (REG_READ(GPIO_OUT_REG) >> PIN_OUT) & 1;
    double mhz = esp_rom_get_cpu_ticks_per_us();
    printf("#T0 GPIO_OUT_REG 0x%08lX: sau W1TS bit = %d, sau W1TC bit = %d: %s\n", (unsigned long)GPIO_OUT_REG, m1, m0, kq(m1 == 1 && m0 == 0));
    printf("cach_ghi,chu_ky_CPU,ns\nvong_rong,%.1f,%.0f\ngpio_set_level,%.1f,%.0f\nREG_WRITE,%.1f,%.0f\n",
           (double)rong / n, 1e3 * rong / n / mhz, (double)b / n, 1e3 * b / n / mhz, (double)c / n, 1e3 * c / n / mhz);
}

static void menu(void) { printf("\n#MENU 1 thanh ghi | 2 tan so | 3 quet CT | 4 AVG | 5 doc tre | 6 I2C | 7 nut | 8 timer | 9 xung | 0 GPIO\n"); }

static void main_task(void *arg)
{
    h_main = xTaskGetCurrentTaskHandle();
    gpio_config_t ga = { .pin_bit_mask = 1ULL << PIN_ALERT, .mode = GPIO_MODE_INPUT, .pull_up_en = 1, .intr_type = GPIO_INTR_NEGEDGE };
    gpio_config_t gb = { .pin_bit_mask = 1ULL << PIN_BTN, .mode = GPIO_MODE_INPUT, .pull_up_en = 1, .intr_type = GPIO_INTR_ANYEDGE };
    gpio_config_t gi = { .pin_bit_mask = 1ULL << PIN_IN, .mode = GPIO_MODE_INPUT, .pull_down_en = 1, .intr_type = GPIO_INTR_ANYEDGE };
    gpio_config_t go = { .pin_bit_mask = 1ULL << PIN_OUT, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&ga); gpio_config(&gb); gpio_config(&gi); gpio_config(&go); gpio_set_level(PIN_OUT, 0);
    gpio_install_isr_service(0);                          /* goi tu core 1 nen ngat chay tren core 1 */
    gpio_isr_handler_add(PIN_ALERT, alert_isr, NULL); gpio_intr_disable(PIN_ALERT);
    gpio_isr_handler_add(PIN_BTN, btn_isr, NULL);     gpio_intr_disable(PIN_BTN);
    gpio_isr_handler_add(PIN_IN, in_isr, NULL);       gpio_intr_disable(PIN_IN);
    printf("#BOOT logger_test, tick %d Hz, CPU %lu MHz\n", configTICK_RATE_HZ, (unsigned long)esp_rom_get_cpu_ticks_per_us());
    void (*bai[10])(void) = { t0_thanh_ghi_gpio, t1_thanh_ghi, t2_tan_so, t3_quet_ct, t4_avg, t5_doc_tre, t6_i2c, t7_nut, t8_timer, t9_xung };
    menu();
    while (1) {
        uint8_t c;
        if (uart_read_bytes(UART_NUM_0, &c, 1, pdMS_TO_TICKS(200)) != 1 || c < '0' || c > '9') continue;
        printf("\n#BAT_DAU %c\n", c); bai[c - '0'](); printf("#XONG %c\n", c); menu();
    }
}

void app_main(void)
{
    uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0);
    s_done = xSemaphoreCreateBinary();
    i2c_master_bus_config_t bc = { .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));
    i2c_speed(400000);
    xTaskCreatePinnedToCore(main_task, "test", 8192, NULL, 20, NULL, 1);
}
