/*
 * Gateway v1.1 (Tuan 16) - nhan goi gom nhieu ban tin, chon duoc DTIM
 * Nap cho: U4 (kit Gateway). Chon khi build:
 *   T1, T2: sdkconfig.defaults                               DTIM 1
 *   T3, T4: sdkconfig.defaults;sdkconfig.defaults.dtim10     DTIM 10
 *
 * Khac v1.0:
 *  - Mot goi co the chua nhieu ban tin DATA 64 byte lien nhau. Moi ban tin in mot dong G (cung t_us).
 *  - Moi goi co ban tin moi thi phat mot xung GW_RX va tra mot ACK mang seq cua ban tin cuoi.
 *  - Goi chi co mot ban tin thi chay y nhu v1.0.
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "iot1_protocol.h"

#define PIN_GWRX 25
#define SEQ_MAX 65536
#define SO_BAN_TIN_MAX 16
static uint8_t g_seen[SEQ_MAX / 8];
static uint32_t g_cur_run, g_unique, g_dup, g_bad;

static int sta_rssi(void)
{
    wifi_sta_list_t l;
    if (esp_wifi_ap_get_sta_list(&l) == ESP_OK && l.num > 0) return l.sta[0].rssi;
    return 0;
}

/* Goi hop le: do dai la boi cua 64 byte, moi ban tin dung magic, dung loai, cung run_id */
static bool goi_hop_le(const uint8_t *buf, int n)
{
    const int m = n / (int)sizeof(iot1_data_t);
    if (n % (int)sizeof(iot1_data_t) || m < 1 || m > SO_BAN_TIN_MAX) return false;
    const iot1_data_t *d = (const iot1_data_t *)buf;
    for (int i = 0; i < m; i++)
        if (d[i].magic != IOT1_MAGIC || d[i].type != IOT1_PKT_DATA || d[i].run_id != d[0].run_id) return false;
    return true;
}

void app_main(void)
{
    gpio_config_t g = { .pin_bit_mask = 1ULL << PIN_GWRX, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&g); gpio_set_level(PIN_GWRX, 0);

    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&ic);
    wifi_config_t ac = { 0 };
    strlcpy((char *)ac.ap.ssid, CONFIG_GW_SSID, sizeof ac.ap.ssid);
    strlcpy((char *)ac.ap.password, CONFIG_GW_PASS, sizeof ac.ap.password);
    ac.ap.ssid_len = strlen(CONFIG_GW_SSID);
    ac.ap.channel = CONFIG_GW_CHANNEL;
    ac.ap.authmode = WIFI_AUTH_WPA2_PSK;
    ac.ap.max_connection = 2;
    ac.ap.beacon_interval = CONFIG_GW_BEACON_TU;
    ac.ap.dtim_period = CONFIG_GW_DTIM;
    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &ac);
    esp_wifi_start();
    printf("#GW_HDR,gateway_v1.1,ssid=%s,channel=%d,beacon_tu=%d,dtim=%d,port=%d\n",
           CONFIG_GW_SSID, CONFIG_GW_CHANNEL, CONFIG_GW_BEACON_TU, CONFIG_GW_DTIM, IOT1_UDP_PORT);

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in me = { .sin_family = AF_INET, .sin_port = htons(IOT1_UDP_PORT), .sin_addr.s_addr = htonl(INADDR_ANY) };
    bind(s, (struct sockaddr *)&me, sizeof me);
    struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);

    static uint8_t buf[1600];
    int64_t t_stat = esp_timer_get_time();
    while (1) {
        struct sockaddr_in src; socklen_t sl = sizeof src;
        int n = recvfrom(s, buf, sizeof buf, 0, (struct sockaddr *)&src, &sl);
        int64_t t = esp_timer_get_time();
        if (n >= 12 && ((iot1_data_t *)buf)->magic == IOT1_MAGIC) {
            uint8_t type = buf[4];
            if (type == IOT1_PKT_DATA && goi_hop_le(buf, n)) {
                const int m = n / (int)sizeof(iot1_data_t);
                iot1_data_t *d = (iot1_data_t *)buf;
                if (d->run_id != g_cur_run) {             /* luot do moi: xoa bang seq va bo dem */
                    memset(g_seen, 0, sizeof g_seen); g_cur_run = d->run_id; g_unique = g_dup = 0;
                }
                static bool dup[SO_BAN_TIN_MAX];
                bool co_moi = false;
                for (int i = 0; i < m; i++) {
                    uint32_t k = d[i].seq % SEQ_MAX;
                    dup[i] = g_seen[k / 8] & (1 << (k % 8));
                    if (!dup[i]) { g_seen[k / 8] |= 1 << (k % 8); g_unique++; co_moi = true; }
                    else g_dup++;
                }
                if (co_moi) { gpio_set_level(PIN_GWRX, 1); esp_rom_delay_us(50); gpio_set_level(PIN_GWRX, 0); }
                iot1_data_t *c = &d[m - 1];               /* ACK theo ban tin cuoi trong goi */
                iot1_ack_t a = { .magic = IOT1_MAGIC, .type = IOT1_PKT_ACK, .node_id = c->node_id, .run_id = c->run_id, .seq = c->seq };
                sendto(s, &a, sizeof a, 0, (struct sockaddr *)&src, sl);   /* van ACK goi trung (ACK truoc co the da mat) */
                int rssi = sta_rssi();
                for (int i = 0; i < m; i++)
                    printf("G,%lld,%lu,%lu,%d,%d\n", (long long)t, (unsigned long)d[i].run_id, (unsigned long)d[i].seq, rssi, dup[i]);
            } else if (type == IOT1_PKT_LOG) {
                iot1_log_pkt_t *p = (iot1_log_pkt_t *)buf;
                for (int i = 0; i < p->count && 12 + (i + 1) * (int)sizeof(iot1_log_entry_t) <= n; i++)
                    printf("L,%lu,%lld,%lu,%u\n", (unsigned long)p->run_id, (long long)p->e[i].t_us,
                           (unsigned long)p->e[i].seq, p->e[i].event);
            } else if (type == IOT1_PKT_LOG_END) {
                iot1_log_pkt_t *p = (iot1_log_pkt_t *)buf;
                printf("#LOG_END,%lu,chunks=%u\n", (unsigned long)p->run_id, p->chunk);
            } else g_bad++;
        } else if (n > 0) g_bad++;
        if (t - t_stat >= 60000000) {
            printf("#GSTAT,run=%lu,rx_unique=%lu,rx_dup=%lu,rx_bad=%lu,rssi=%d\n", (unsigned long)g_cur_run,
                   (unsigned long)g_unique, (unsigned long)g_dup, (unsigned long)g_bad, sta_rssi());
            t_stat = t;
        }
    }
}
