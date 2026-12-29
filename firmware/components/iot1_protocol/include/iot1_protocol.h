/*
 * iot1_protocol.h - protocol_v1 dung chung cho DUT va Gateway (IoT-1, Nhom 3)
 *
 * Moi goi bat dau bang magic "IOT1" va 1 byte loai goi.
 * Kich thuoc goi DATA co dinh 64 byte (payload ung dung theo de bai).
 */
#pragma once
#include <stdint.h>

#define IOT1_MAGIC        0x31544F49u   /* "IOT1" little-endian */
#define IOT1_UDP_PORT     5005
#define IOT1_GATEWAY_IP   "192.168.4.1" /* dia chi mac dinh cua SoftAP ESP32 */

enum {
    IOT1_PKT_DATA    = 1,  /* DUT -> Gateway, 64 byte          */
    IOT1_PKT_ACK     = 2,  /* Gateway -> DUT                   */
    IOT1_PKT_LOG     = 3,  /* DUT -> Gateway, log RAM sau do   */
    IOT1_PKT_LOG_END = 4,  /* DUT -> Gateway, ket thuc log     */
};

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t  type;        /* IOT1_PKT_DATA */
    uint8_t  node_id;
    uint16_t reserved;
    uint32_t run_id;
    uint32_t seq;
    int64_t  t_us;        /* esp_timer cua DUT luc tao goi */
    uint8_t  pad[40];     /* du lieu gia lap, tong 64 byte */
} iot1_data_t;

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t  type;        /* IOT1_PKT_ACK */
    uint8_t  node_id;
    uint16_t reserved;
    uint32_t run_id;
    uint32_t seq;
} iot1_ack_t;

/* Mot ban ghi su kien trong log RAM cua DUT (16 byte) */
typedef struct __attribute__((packed)) {
    int64_t  t_us;
    uint32_t seq;
    uint8_t  event;       /* xem iot1_event_t */
    uint8_t  pad[3];
} iot1_log_entry_t;

typedef enum {
    EV_BOOT = 0, EV_RUN_START = 1, EV_CONNECT_START, EV_GOT_IP, EV_DISCONNECT,
    EV_TX_START, EV_ACK_RX, EV_TIMEOUT, EV_SEND_ERR, EV_TX_END, EV_RUN_END,
    EV_TAO,               /* 11, tu DUT v1.1: tao mot ban tin (co the chua gui) */
} iot1_event_t;

#define IOT1_LOG_PER_PKT  80   /* 80 x 16 = 1280 byte moi goi LOG */

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t  type;        /* IOT1_PKT_LOG hoac IOT1_PKT_LOG_END */
    uint8_t  count;       /* so ban ghi trong goi */
    uint16_t chunk;       /* so thu tu goi log */
    uint32_t run_id;
    iot1_log_entry_t e[IOT1_LOG_PER_PKT];
} iot1_log_pkt_t;

_Static_assert(sizeof(iot1_data_t) == 64, "goi DATA phai dung 64 byte");
_Static_assert(sizeof(iot1_log_entry_t) == 16, "ban ghi log 16 byte");
