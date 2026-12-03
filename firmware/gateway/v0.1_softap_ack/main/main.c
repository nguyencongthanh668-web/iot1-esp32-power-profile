/*
 * Gateway v0.1 (Tuan 13-14) - SoftAP co dinh + tra ACK UDP
 * Nap cho: U4 (kit Gateway), cap nguon USB rieng, mo Serial Monitor de xem log.
 *
 * - Phat SoftAP "IOT1_GW" (WPA2, kenh 6, beacon 100 TU, DTIM 1).
 * - Nhan goi DATA cong 5005, tra ACK (run_id, seq) ngay, in 1 dong moi goi.
 * Han che: chua phat xung bao nhan cho logger, chua loai goi trung, log dang chu de doc.
 * Co the thu truoc voi dien thoai/PC: gui UDP 64 byte vao 192.168.4.1:5005.
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "iot1_protocol.h"

void app_main(void)
{
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&ic);
    wifi_config_t ac = { .ap = { .ssid = "IOT1_GW", .password = "iot1nhom5", .ssid_len = 7, .channel = 6,
                                 .authmode = WIFI_AUTH_WPA2_PSK, .max_connection = 2,
                                 .beacon_interval = 100, .dtim_period = 1 } };
    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &ac);
    esp_wifi_start();
    printf("#GW v0.1: SoftAP IOT1_GW kenh 6, cho goi UDP cong %d\n", IOT1_UDP_PORT);

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in me = { .sin_family = AF_INET, .sin_port = htons(IOT1_UDP_PORT), .sin_addr.s_addr = htonl(INADDR_ANY) };
    bind(s, (struct sockaddr *)&me, sizeof me);

    uint8_t buf[1500];
    while (1) {
        struct sockaddr_in src; socklen_t sl = sizeof src;
        int n = recvfrom(s, buf, sizeof buf, 0, (struct sockaddr *)&src, &sl);
        if (n != sizeof(iot1_data_t)) continue;
        iot1_data_t *d = (iot1_data_t *)buf;
        if (d->magic != IOT1_MAGIC || d->type != IOT1_PKT_DATA) continue;
        iot1_ack_t a = { .magic = IOT1_MAGIC, .type = IOT1_PKT_ACK, .node_id = d->node_id, .run_id = d->run_id, .seq = d->seq };
        sendto(s, &a, sizeof a, 0, (struct sockaddr *)&src, sl);
        printf("t=%lld run=%lu seq=%lu -> ACK\n", (long long)esp_timer_get_time(), (unsigned long)d->run_id, (unsigned long)d->seq);
    }
}
