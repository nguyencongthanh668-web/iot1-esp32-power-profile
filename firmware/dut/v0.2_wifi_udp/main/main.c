/*
 * DUT v0.2 (Tuan 15) - ket noi Gateway, gui UDP moi 5 s, cho ACK, phat marker
 * Nap cho: U3 (kit DUT). Dung cho: buoc I6 (tich hop mang), chay voi Gateway v0.1/v1.0.
 *
 * - STA ket noi SoftAP "IOT1_GW" cua Gateway, WIFI_PS_NONE (chua so sanh cau hinh).
 * - S1 = 1 tu luc bat dau ket noi den khi nhan IP; S0 = 1 tu truoc khi gui den khi co ACK/timeout.
 * - In log qua USB (ESP_LOGI) de quan sat: CHI dung khi thu chuc nang, KHONG dung khi do
 *   vi UART lam tang dong va giu CPU thuc. Ban do chinh xac la v1.0.
 * Chua co: chon C0/C1/C2, log RAM, cua so do 30 phut, ket noi lai co do t_rc.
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
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "iot1_protocol.h"

#define PIN_S0 25
#define PIN_S1 26
#define SSID "IOT1_GW"
#define PASS "iot1nhom5"
static const char *TAG = "dut_v0.2";
static EventGroupHandle_t eg;
#define BIT_IP BIT0

static void on_event(void *a, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        gpio_set_level(PIN_S1, 1); esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        xEventGroupClearBits(eg, BIT_IP);
        gpio_set_level(PIN_S1, 1); ESP_LOGW(TAG, "mat ket noi, thu lai"); esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        gpio_set_level(PIN_S1, 0); ESP_LOGI(TAG, "co IP"); xEventGroupSetBits(eg, BIT_IP);
    }
}

void app_main(void)
{
    gpio_config_t g = { .pin_bit_mask = (1ULL << PIN_S0) | (1ULL << PIN_S1), .mode = GPIO_MODE_OUTPUT };
    gpio_config(&g); gpio_set_level(PIN_S0, 0); gpio_set_level(PIN_S1, 0);

    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    eg = xEventGroupCreate();
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&ic);
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    wifi_config_t wc = { 0 };
    strcpy((char *)wc.sta.ssid, SSID); strcpy((char *)wc.sta.password, PASS);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wc);
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_start();
    xEventGroupWaitBits(eg, BIT_IP, false, true, portMAX_DELAY);

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    struct sockaddr_in gw = { .sin_family = AF_INET, .sin_port = htons(IOT1_UDP_PORT) };
    inet_pton(AF_INET, IOT1_GATEWAY_IP, &gw.sin_addr);

    uint32_t run_id = esp_random(), seq = 0, n_ack = 0;
    TickType_t next = xTaskGetTickCount();
    while (1) {
        vTaskDelayUntil(&next, pdMS_TO_TICKS(5000));   /* han ke tiep tinh tu cung moc, khong cong don tre */
        iot1_data_t d = { .magic = IOT1_MAGIC, .type = IOT1_PKT_DATA, .node_id = 1,
                          .run_id = run_id, .seq = seq, .t_us = esp_timer_get_time() };
        gpio_set_level(PIN_S0, 1);
        sendto(s, &d, sizeof d, 0, (struct sockaddr *)&gw, sizeof gw);
        iot1_ack_t a;
        int r = recv(s, &a, sizeof a, 0);
        bool ok = (r == sizeof a && a.magic == IOT1_MAGIC && a.type == IOT1_PKT_ACK && a.run_id == run_id && a.seq == seq);
        gpio_set_level(PIN_S0, 0);
        if (ok) n_ack++;
        ESP_LOGI(TAG, "seq %lu: %s (ACK %lu/%lu)", (unsigned long)seq, ok ? "ACK" : "TIMEOUT", (unsigned long)n_ack, (unsigned long)seq + 1);
        seq++;
    }
}
