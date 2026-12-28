#include "ui_link.h"

#include <stdio.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "midi_link.h"
#include "screen.h"
#include "ui_wire.h"

#define PERIOD_MS 33      /* 30 pictures a second at most */
#define ALL_US    1000000 /* everything again this often: a late listener, a lost packet */

static ui_wire_tx_t tx;

static void ui_link_task(void *arg)
{
    (void)arg;
    int64_t next_all = 0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
        if (!midi_link_cable()) {
            next_all = 0; /* a bridge that comes back gets everything at once */
            continue;
        }
        ui_state_t s;
        screen_get(&s);
        int64_t now = esp_timer_get_time();
        ui_wire_put(&tx, &s, now >= next_all);
        if (now >= next_all) next_all = now + ALL_US;
        uint8_t pkt[UI_WIRE_MAX];
        size_t n;
        while ((n = ui_wire_next(&tx, pkt)) > 0) {
            /* One at a time, only onto an idle cable: a note waits for one packet at most (~1 ms). */
            while (!midi_link_idle()) vTaskDelay(1);
            midi_link_screen(pkt, n);
        }
    }
}

void ui_link_init(void)
{
    ui_wire_tx_init(&tx);
    if (xTaskCreatePinnedToCore(ui_link_task, "ui_link", 3584, NULL, 2, NULL, 1) != pdPASS) {
        printf("ui link: no task\n");
    }
}
