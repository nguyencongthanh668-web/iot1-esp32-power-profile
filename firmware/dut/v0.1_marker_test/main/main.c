/*
 * DUT v0.1 (Tuan 14) - phat marker theo mau biet truoc, chua dung Wi-Fi
 * Nap cho: U3 (kit DUT). Dung cho: buoc I5 (do nen, kiem tra logger bat dung canh).
 *
 * Chu ky 20 s lap lai:
 *   - 10 s "nghi": task cho bang vTaskDelay (CPU co the vao idle)
 *   - 10 s "ban":  CPU tinh toan lien tuc  -> dong tang ro, de thay tren INA226
 *   - S1 (GPIO26) = 1 trong pha ban, = 0 trong pha nghi
 *   - S0 (GPIO25) phat 1 xung 100 ms moi 1 s trong pha nghi (10 xung/chu ky)
 * Logger phai ghi dung: moi chu ky 2 canh S1 va 20 canh S0.
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#define PIN_S0 25
#define PIN_S1 26

void app_main(void)
{
    gpio_config_t g = { .pin_bit_mask = (1ULL << PIN_S0) | (1ULL << PIN_S1), .mode = GPIO_MODE_OUTPUT };
    gpio_config(&g);
    gpio_set_level(PIN_S0, 0);
    gpio_set_level(PIN_S1, 0);
    uint32_t cycle = 0;
    volatile uint32_t x = 1;
    while (1) {
        printf("chu ky %lu\n", (unsigned long)cycle++);   /* chi thay khi con cam USB */
        for (int i = 0; i < 10; i++) {                   /* pha nghi */
            gpio_set_level(PIN_S0, 1);
            vTaskDelay(pdMS_TO_TICKS(100));
            gpio_set_level(PIN_S0, 0);
            vTaskDelay(pdMS_TO_TICKS(900));
        }
        gpio_set_level(PIN_S1, 1);                       /* pha ban */
        int64_t t_end = esp_timer_get_time() + 10000000;
        while (esp_timer_get_time() < t_end) {
            for (int k = 0; k < 10000; k++) x = x * 1103515245u + 12345u;
            vTaskDelay(1);                               /* nhuong 1 tick cho watchdog */
        }
        gpio_set_level(PIN_S1, 0);
    }
}
