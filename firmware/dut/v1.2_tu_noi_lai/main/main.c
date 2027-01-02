/*
 * DUT v1.2 (Tuan 17) - nhu v1.1, them tu noi lai Wi-Fi khi nhieu goi lien tiep khong co ACK
 * Nap cho: U3 (kit DUT). Chi dung cau hinh C2. Chon khi build:
 *   T1, T4: sdkconfig.defaults;sdkconfig.defaults.c2                          gui moi 5 s, nhu v1.0
 *   T2, T3: sdkconfig.defaults;sdkconfig.defaults.c2;sdkconfig.defaults.gom6  gom 6 ban tin, gui moi 30 s
 *
 * Khac v1.0:
 *  - Van tao mot ban tin 64 byte moi 5 s (dung esp_timer nhu cu), nhung cat vao RAM.
 *    Du CONFIG_DUT_GOM ban tin thi gui chung mot goi UDP, cho mot ACK.
 *  - Lan nao tao ban tin cung nhay S0 va ghi su kien EV_TAO, ke ca khi khong gui, de van co
 *    moc dong bo dong ho moi 5 s. Lan nao gui thi S0 giu muc cao toi khi co ACK (nhu v1.0).
 *  - Ban tin cuoi cua luot thi gui luon phan dang gom, khong de sot lai trong RAM.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_pm.h"
#include "esp_rom_sys.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "iot1_protocol.h"

#define PIN_S0 25
#define PIN_S1 26
#define LOG_MAX 4096
static const char *TAG = "dut_v1.2";

static EventGroupHandle_t eg;
#define BIT_IP BIT0
static TaskHandle_t h_send;
static iot1_log_entry_t g_log[LOG_MAX];
static volatile uint32_t g_nlog;
static portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t g_run_id;

static void log_ev(uint8_t ev, uint32_t seq)
{
    int64_t t = esp_timer_get_time();
    portENTER_CRITICAL(&g_mux);
    if (g_nlog < LOG_MAX) {
        g_log[g_nlog].t_us = t; g_log[g_nlog].seq = seq; g_log[g_nlog].event = ev;
        g_nlog++;
    }
    portEXIT_CRITICAL(&g_mux);
}

static void on_event(void *a, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        gpio_set_level(PIN_S1, 1); log_ev(EV_CONNECT_START, 0); esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        if (xEventGroupGetBits(eg) & BIT_IP) log_ev(EV_DISCONNECT, 0);
        xEventGroupClearBits(eg, BIT_IP);
        gpio_set_level(PIN_S1, 1); esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        gpio_set_level(PIN_S1, 0); log_ev(EV_GOT_IP, 0); xEventGroupSetBits(eg, BIT_IP);
    }
}

static void period_cb(void *arg) { xTaskNotifyGive(h_send); }   /* chi bao den han, khong lam viec dai */

static void wifi_start(void)
{
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&ic);
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    wifi_config_t wc = { 0 };
    strlcpy((char *)wc.sta.ssid, CONFIG_DUT_SSID, sizeof wc.sta.ssid);
    strlcpy((char *)wc.sta.password, CONFIG_DUT_PASS, sizeof wc.sta.password);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wc);
#if CONFIG_DUT_C0
    esp_wifi_set_ps(WIFI_PS_NONE);
#else
    esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
#endif
    esp_wifi_start();
}

static void send_log(int s, struct sockaddr_in *gw)
{
    static iot1_log_pkt_t p;
    uint32_t n = g_nlog;
    uint16_t chunk = 0;
    for (uint32_t i = 0; i < n; i += IOT1_LOG_PER_PKT) {
        uint32_t k = (n - i < IOT1_LOG_PER_PKT) ? n - i : IOT1_LOG_PER_PKT;
        p.magic = IOT1_MAGIC; p.type = IOT1_PKT_LOG; p.count = (uint8_t)k; p.chunk = chunk++; p.run_id = g_run_id;
        memcpy(p.e, &g_log[i], k * sizeof(iot1_log_entry_t));
        sendto(s, &p, 12 + k * sizeof(iot1_log_entry_t), 0, (struct sockaddr *)gw, sizeof *gw);
        vTaskDelay(pdMS_TO_TICKS(30));
    }
    for (int r = 0; r < 3; r++) {      /* gui LOG_END 3 lan cho chac (UDP co the mat goi) */
        p.magic = IOT1_MAGIC; p.type = IOT1_PKT_LOG_END; p.count = 0; p.chunk = chunk; p.run_id = g_run_id;
        sendto(s, &p, 12, 0, (struct sockaddr *)gw, sizeof *gw);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void send_task(void *arg)
{
    xEventGroupWaitBits(eg, BIT_IP, false, true, portMAX_DELAY);
    vTaskDelay(pdMS_TO_TICKS(CONFIG_DUT_SETTLE_S * 1000));

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in gw = { .sin_family = AF_INET, .sin_port = htons(IOT1_UDP_PORT) };
    inet_pton(AF_INET, IOT1_GATEWAY_IP, &gw.sin_addr);

    esp_timer_handle_t tmr;
    esp_timer_create_args_t ta = { .callback = period_cb, .name = "period" };
    esp_timer_create(&ta, &tmr);

    const int64_t t_end = esp_timer_get_time() + (int64_t)CONFIG_DUT_RUN_MIN * 60 * 1000000;
    const uint32_t n_tong = (uint32_t)CONFIG_DUT_RUN_MIN * 60000 / CONFIG_DUT_PERIOD_MS - 1;   /* 359 ban tin trong 30 phut */
    log_ev(EV_RUN_START, 0);
    esp_timer_start_periodic(tmr, (uint64_t)CONFIG_DUT_PERIOD_MS * 1000);
    static iot1_data_t gom[CONFIG_DUT_GOM];                  /* cac ban tin dang cho gui */
    uint32_t seq = 0, n = 0;
    int khong_ack = 0;                                       /* so goi lien tiep khong co ACK */

    while (esp_timer_get_time() < t_end) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);             /* Blocked den khi den han */
        if (esp_timer_get_time() >= t_end) break;
        gpio_set_level(PIN_S0, 1);
        log_ev(EV_TAO, seq);
        gom[n++] = (iot1_data_t){ .magic = IOT1_MAGIC, .type = IOT1_PKT_DATA, .node_id = CONFIG_DUT_NODE_ID,
                                  .run_id = g_run_id, .seq = seq, .t_us = esp_timer_get_time() };
        if (n < CONFIG_DUT_GOM && seq + 1 < n_tong) {        /* chua du: nhay S0 roi ngu tiep */
            esp_rom_delay_us(200);
            gpio_set_level(PIN_S0, 0);
            seq++;
            continue;
        }
        const int dai = n * sizeof(iot1_data_t);
        log_ev(EV_TX_START, seq);                            /* seq cua ban tin cuoi trong goi */
        if (!(xEventGroupGetBits(eg) & BIT_IP) ||
            sendto(s, gom, dai, 0, (struct sockaddr *)&gw, sizeof gw) != dai) {
            log_ev(EV_SEND_ERR, seq);
        } else {
            int64_t deadline = esp_timer_get_time() + 1000000;   /* timeout ACK 1 s */
            bool acked = false;
            while (!acked) {
                int64_t left = deadline - esp_timer_get_time();
                if (left <= 0) break;
                struct timeval tv = { .tv_sec = left / 1000000, .tv_usec = left % 1000000 };
                setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
                iot1_ack_t a;
                int r = recv(s, &a, sizeof a, 0);
                if (r < 0) break;
                if (r == sizeof a && a.magic == IOT1_MAGIC && a.type == IOT1_PKT_ACK && a.run_id == g_run_id && a.seq == seq)
                    acked = true;                                  /* ACK sai seq / run_id thi bo qua */
            }
            log_ev(acked ? EV_ACK_RX : EV_TIMEOUT, seq);
            khong_ack = acked ? 0 : khong_ack + 1;
            if (CONFIG_DUT_ACK_MAT_TOI_DA > 0 && khong_ack >= CONFIG_DUT_ACK_MAT_TOI_DA) {
                khong_ack = 0;
                esp_wifi_disconnect();                             /* on_event se ghi DISCONNECT roi noi lai */
            }
        }
        log_ev(EV_TX_END, seq);
        gpio_set_level(PIN_S0, 0);                                 /* moi nhanh deu ha S0 */
        n = 0;                                                     /* mat goi thi mat ca nhom, khong gui lai */
        seq++;
    }
    esp_timer_stop(tmr);
    log_ev(EV_RUN_END, seq);

    /* Sau cua so do: cho co IP roi gui log (khong con tinh vao nang luong luot do) */
    xEventGroupWaitBits(eg, BIT_IP, false, true, pdMS_TO_TICKS(30000));
    send_log(s, &gw);
#if CONFIG_DUT_PM_DUMP
    esp_pm_dump_locks(stdout);
#endif
    ESP_LOGI(TAG, "ket thuc luot do, %lu su kien", (unsigned long)g_nlog);
    while (1) vTaskDelay(portMAX_DELAY);
}

void app_main(void)
{
    gpio_config_t g = { .pin_bit_mask = (1ULL << PIN_S0) | (1ULL << PIN_S1), .mode = GPIO_MODE_OUTPUT };
    gpio_config(&g);
    gpio_set_level(PIN_S0, 0); gpio_set_level(PIN_S1, 0);
    gpio_sleep_sel_dis(PIN_S0);          /* giu muc marker khi chip vao light-sleep */
    gpio_sleep_sel_dis(PIN_S1);

#if CONFIG_DUT_C2
    esp_pm_config_t pm = { .max_freq_mhz = 80, .min_freq_mhz = 80, .light_sleep_enable = true };
    ESP_ERROR_CHECK(esp_pm_configure(&pm));
#endif
    g_run_id = esp_random();
    log_ev(EV_BOOT, 0);                  /* ban ghi dau tien: moc khoi dong */
    eg = xEventGroupCreate();
    xTaskCreate(send_task, "send", 6144, NULL, 5, &h_send);
    wifi_start();
}
