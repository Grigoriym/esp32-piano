#include "midi_link.h"

#include <errno.h>
#include <string.h>

#include "driver/uart.h"
#include "driver/uart_vfs.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "mdns.h"
#include "ui_wire.h"

#define HELLO_TIMEOUT_US 3000000LL
#define COPIES           2
#define WIFI_QUEUE       64    /* packets waiting for the WiFi sender */
#define WIFI_SLOW_US     20000 /* a sendto this slow is logged */
#define WIFI_RETRIES     20    /* 1 ms apart: a full WiFi buffer empties in a few ms */

static const char *TAG = "midi_link";

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static struct sockaddr_in peer; /* where the last HELLO came from */
static int64_t last_hello_us;   /* 0: never */
static int sock = -1;           /* replies go out from the HELLO port too: the PC's
                       * firewall only lets them in as replies */
static uint16_t seq;
typedef struct {
    struct sockaddr_in to;
    uint8_t len;
    uint8_t pkt[11];
} wifi_pkt_t;
static QueueHandle_t wifi_queue;     /* the scan never waits on WiFi: a stall there held up the beat */
static uint32_t wifi_dropped;        /* packets the full queue turned away */
static int64_t last_serial_hello_us; /* 0: never; the bridge on the USB cable */
static QueueHandle_t beat_queue;     /* the beat list's lines, MIDI_LINK_LINE each */
static QueueHandle_t knob_queue;     /* the tablet's knob, an int each */
static QueueHandle_t desk_queue;     /* the desk's messages from the cable, 3 bytes each */

#define SERIAL_UART   UART_NUM_0 /* the console: frames go between the log lines */
#define SERIAL_TX_BUF 4096

static bool recent(int64_t t)
{
    return t != 0 && esp_timer_get_time() - t < HELLO_TIMEOUT_US;
}

/* "DESK ss dd dd" (hex): one of the desk's messages, passed on by the bridge. */
static void desk_line(const char *line, size_t n)
{
    if (n != 13 || memcmp(line, "DESK ", 5) != 0 || !desk_queue) return;
    uint8_t msg[3];
    for (int i = 0; i < 3; i++) {
        unsigned v = 0;
        for (int j = 0; j < 2; j++) {
            char c = line[5 + i * 3 + j];
            int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (d < 0) return;
            v = v * 16 + (unsigned)d;
        }
        msg[i] = (uint8_t)v;
    }
    xQueueSend(desk_queue, msg, 0); /* full: dropped, the scan is far behind anyway */
}

/* "KNOB +1", "KNOB -1" or "KNOB press": the tablet's, through the bridge. */
static void knob_line(const char *line)
{
    int step = strcmp(line, "KNOB +1") == 0 ? 1 : strcmp(line, "KNOB -1") == 0 ? -1 : 0;
    if (step == 0 && strcmp(line, "KNOB press") != 0) return;
    if (knob_queue) xQueueSend(knob_queue, &step, 0); /* full: dropped, 16 turns are waiting */
}

bool midi_link_knob(int *step)
{
    return knob_queue && xQueueReceive(knob_queue, step, 0) == pdTRUE;
}

static uint8_t scope[MIDI_LINK_SCOPE_N]; /* the latest spectrum, 0..63 a band */
static uint32_t scope_frame;             /* counts the waves that came */

/* "SCOPE " + one char a band ('0' + 0..63). */
static void scope_line(const char *line, size_t n)
{
    if (n != 6 + MIDI_LINK_SCOPE_N || memcmp(line, "SCOPE ", 6) != 0) return;
    uint8_t v[MIDI_LINK_SCOPE_N];
    for (size_t i = 0; i < MIDI_LINK_SCOPE_N; i++) {
        int c = line[6 + i] - '0';
        if (c < 0 || c > 63) return;
        v[i] = (uint8_t)c;
    }
    taskENTER_CRITICAL(&lock);
    memcpy(scope, v, sizeof(scope));
    scope_frame++;
    taskEXIT_CRITICAL(&lock);
}

uint32_t midi_link_scope(uint8_t out[MIDI_LINK_SCOPE_N])
{
    taskENTER_CRITICAL(&lock);
    memcpy(out, scope, sizeof(scope));
    uint32_t f = scope_frame;
    taskEXIT_CRITICAL(&lock);
    return f;
}

bool midi_link_desk(uint8_t msg[3])
{
    return desk_queue && xQueueReceive(desk_queue, msg, 0) == pdTRUE;
}

bool midi_link_beat(char line[MIDI_LINK_LINE])
{
    return beat_queue && xQueueReceive(beat_queue, line, 0) == pdTRUE;
}

/* A whole line from the cable, n characters, room for one more. */
static void got_line(char *line, size_t n)
{
    if (n == 5 && memcmp(line, "HELLO", 5) == 0) {
        bool was = recent(last_serial_hello_us);
        taskENTER_CRITICAL(&lock);
        last_serial_hello_us = esp_timer_get_time();
        taskEXIT_CRITICAL(&lock);
        if (!was) ESP_LOGI(TAG, "PC bridge on the USB cable");
    } else if (n > 5 && (memcmp(line, "BEAT ", 5) == 0 || memcmp(line, "KEPT ", 5) == 0)) {
        line[n] = 0;
        if (beat_queue) xQueueSend(beat_queue, line, 0); /* full: dropped, the PC asks again */
    } else if (n > 0 && line[0] == 'K') {
        line[n] = 0;
        knob_line(line);
    } else if (n > 0 && line[0] == 'S') {
        scope_line(line, n);
    } else {
        desk_line(line, n);
    }
}

/* "HELLO", "DESK", "KNOB", "SCOPE" and the beat list's lines from the bridge on the USB cable. */
static void serial_hello_task(void *param)
{
    static char line[MIDI_LINK_LINE];
    size_t n = 0;
    while (true) {
        uint8_t chunk[64];
        int got = uart_read_bytes(SERIAL_UART, chunk, sizeof(chunk), pdMS_TO_TICKS(20));
        for (int k = 0; k < got; k++) {
            uint8_t c = chunk[k];
            if (c == '\n' || c == '\r') {
                got_line(line, n);
                n = 0;
            } else if (n < sizeof(line) - 1) {
                line[n++] = (char)c;
            }
        }
    }
}

/* The cable: the UART driver (writes queue instead of blocking the scan), and
 * the HELLO reader. Log lines keep going out as before. */
static void serial_init(void)
{
    if (uart_driver_install(SERIAL_UART, 2048, SERIAL_TX_BUF, 0, NULL, 0) != ESP_OK) {
        ESP_LOGE(TAG, "no UART driver: no MIDI on the cable");
        return;
    }
    uart_vfs_dev_use_driver(SERIAL_UART);
    knob_queue = xQueueCreate(16, sizeof(int));
    desk_queue = xQueueCreate(64, 3);
    beat_queue = xQueueCreate(8, MIDI_LINK_LINE);
    xTaskCreate(serial_hello_task, "midi_serial", 2560, NULL, 5, NULL);
}

/* One packet on the cable: 0xF5 (never in UTF-8 text), length, packet, sum. */
static void serial_send(const uint8_t *pkt, size_t len)
{
    uint8_t frame[16] = {0xf5, (uint8_t)len};
    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        frame[2 + i] = pkt[i];
        sum += pkt[i];
    }
    frame[2 + len] = sum;
    uart_write_bytes(SERIAL_UART, frame, 3 + len); /* one call: no log text inside it */
}

/* Sends what midi_link_send_at queued; sendto can block for a long time while
 * WiFi stalls, and only this task waits then. */
static void wifi_send_task(void *param)
{
    wifi_pkt_t p;
    while (true) {
        if (xQueueReceive(wifi_queue, &p, portMAX_DELAY) != pdTRUE) continue;
        int64_t t = esp_timer_get_time();
        /* A burst (RESET sends ~40 messages) fills lwIP's WiFi buffers and sendto
         * fails with ENOMEM: both copies of the burst's tail were lost (2026-11-08,
         * RESET's Hold-off never arrived). Wait for room instead of dropping. */
        int failed = 0;
        for (int i = 0; i < COPIES; i++) {
            int tries = 0;
            while (sendto(sock, p.pkt, p.len, 0, (struct sockaddr *)&p.to, sizeof(p.to)) < 0) {
                if (errno != ENOMEM || ++tries > WIFI_RETRIES) {
                    failed++;
                    break;
                }
                vTaskDelay(1);
            }
        }
        if (failed == COPIES) ESP_LOGW(TAG, "WiFi send failed: errno %d", errno);
        int64_t took = esp_timer_get_time() - t;
        if (took > WIFI_SLOW_US) {
            ESP_LOGW(TAG, "WiFi send blocked %lld ms", took / 1000);
        }
        taskENTER_CRITICAL(&lock);
        uint32_t dropped = wifi_dropped;
        wifi_dropped = 0;
        taskEXIT_CRITICAL(&lock);
        if (dropped) ESP_LOGW(TAG, "WiFi queue full: %lu packets not sent", (unsigned long)dropped);
    }
}

static void hello_task(void *param)
{
    char buf[16];
    while (true) {
        struct sockaddr_in from;
        socklen_t from_len = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&from, &from_len);
        if (n != 5 || memcmp(buf, "HELLO", 5) != 0) {
            continue;
        }
        bool was = recent(last_hello_us);
        taskENTER_CRITICAL(&lock);
        peer = from;
        last_hello_us = esp_timer_get_time();
        taskEXIT_CRITICAL(&lock);
        if (!was) {
            ESP_LOGI(TAG, "PC bridge at %s:%u", inet_ntoa(from.sin_addr), ntohs(from.sin_port));
        }
    }
}

void midi_link_init(const char *hostname, bool wifi)
{
    serial_init();
    if (!wifi) return; /* the USB cable only */
    if (mdns_init() == ESP_OK) {
        mdns_hostname_set(hostname);
        mdns_service_add(NULL, "_chicco-midi", "_udp", MIDI_LINK_PORT, NULL, 0);
    } else {
        ESP_LOGW(TAG, "mDNS failed: the PC needs the IP");
    }
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(MIDI_LINK_PORT),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (sock < 0 || bind(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        ESP_LOGE(TAG, "can't listen on UDP %d", MIDI_LINK_PORT);
        sock = -1;
        return;
    }
    xTaskCreate(hello_task, "midi_hello", 3072, NULL, 5, NULL);
    wifi_queue = xQueueCreate(WIFI_QUEUE, sizeof(wifi_pkt_t));
    xTaskCreate(wifi_send_task, "midi_wifi", 3072, NULL, 4, NULL);
}

static bool wifi_connected(void)
{
    taskENTER_CRITICAL(&lock);
    int64_t t = last_hello_us;
    taskEXIT_CRITICAL(&lock);
    return recent(t);
}

static bool serial_connected(void)
{
    taskENTER_CRITICAL(&lock);
    int64_t t = last_serial_hello_us;
    taskEXIT_CRITICAL(&lock);
    return recent(t);
}

bool midi_link_cable(void)
{
    return serial_connected();
}

bool midi_link_idle(void)
{
    size_t room = 0;
    /* An empty buffer reports its size less a header; the last bytes in the UART's own FIFO don't count. */
    return uart_get_tx_buffer_free_size(SERIAL_UART, &room) == ESP_OK && room >= SERIAL_TX_BUF - 64;
}

void midi_link_screen(const uint8_t *pkt, size_t len)
{
    uint8_t frame[UI_WIRE_MAX + 3] = {0xf6, (uint8_t)len};
    if (len == 0 || len > UI_WIRE_MAX) return;
    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        frame[2 + i] = pkt[i];
        sum += pkt[i];
    }
    frame[2 + len] = sum;
    uart_write_bytes(SERIAL_UART, frame, 3 + len); /* one call, as in serial_send */
}

bool midi_link_connected(void)
{
    return wifi_connected() || serial_connected();
}

void midi_link_send(const uint8_t *msg, size_t len)
{
    midi_link_send_at(msg, len, 0);
}

void midi_link_send_at(const uint8_t *msg, size_t len, int64_t at_us)
{
    bool wifi = sock >= 0 && wifi_connected();
    bool cable = serial_connected();
    if (len == 0 || len > 3 || (!wifi && !cable)) {
        return;
    }
    taskENTER_CRITICAL(&lock);
    struct sockaddr_in to = peer;
    taskEXIT_CRITICAL(&lock);
    int64_t now = esp_timer_get_time();
    int64_t delay = (at_us - now) / 100;
    delay = delay < 0 ? 0 : delay > 0xffff ? 0xffff : delay;
    uint32_t sent = (uint32_t)now;
    uint8_t pkt[11] = {
        seq >> 8,           seq & 0xff,  sent >> 24, (sent >> 16) & 0xff,
        (sent >> 8) & 0xff, sent & 0xff, delay >> 8, delay & 0xff,
    };
    memcpy(&pkt[8], msg, len);
    seq++;
    /* Both ways when both are up, the same sequence number: the bridge plays
     * whichever comes first (the cable) and drops the rest. */
    if (cable) serial_send(pkt, 8 + len);
    if (wifi && wifi_queue) {
        wifi_pkt_t p = {.to = to, .len = (uint8_t)(8 + len)};
        memcpy(p.pkt, pkt, 8 + len);
        if (xQueueSend(wifi_queue, &p, 0) != pdTRUE) {
            taskENTER_CRITICAL(&lock);
            wifi_dropped++;
            taskEXIT_CRITICAL(&lock);
        }
    }
}
