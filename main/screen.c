#include "screen.h"

#include <stdio.h>
#include <string.h>

#include "display.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define POLL_MS 30 /* a change shows within this */

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static ui_state_t s_next; /* written by the scan loop */

static void draw(canvas_t *c, void *ctx)
{
    ui_render(c, ctx);
}

/* Field by field: memcmp would also compare the padding. The names are
 * pointers to keymap's constant strings, so the same name is the same pointer.
 * A new ui_state_t field goes here too, or it shows only when something else
 * changes (2026-11-06: the metronome's header waited for a key press). */
static bool same(const ui_state_t *a, const ui_state_t *b)
{
    return a->pc == b->pc && a->demo == b->demo && a->button == b->button && a->sound == b->sound
           && a->volume == b->volume && a->octave == b->octave && a->beat == b->beat
           && a->beat_bpm == b->beat_bpm && a->loop == b->loop && a->loop_layers == b->loop_layers
           && a->screen == b->screen && a->keys == b->keys && a->held == b->held
           && memcmp(a->notes, b->notes, sizeof(a->notes)) == 0 && a->metro_vol_on == b->metro_vol_on
           && a->metro_vol == b->metro_vol && a->metro_on == b->metro_on && a->metro_bpm == b->metro_bpm
           && a->metro_flash == b->metro_flash && a->fx == b->fx && a->layer_cursor == b->layer_cursor
           && a->layer_muted == b->layer_muted && a->layer_pending == b->layer_pending
           && a->layer_sound[0] == b->layer_sound[0] && a->layer_sound[1] == b->layer_sound[1]
           && a->layer_sound[2] == b->layer_sound[2] && a->layer_sound[3] == b->layer_sound[3]
           && a->deck[0] == b->deck[0] && a->deck[1] == b->deck[1]
           && memcmp(a->deck_note, b->deck_note, sizeof(a->deck_note)) == 0
           /* Always filled in, for the tablet: no redraw here for what this page doesn't show. */
           && (a->screen != UI_SCREEN_DEBUG || memcmp(&a->dbg, &b->dbg, sizeof(a->dbg)) == 0)
           && (a->screen != UI_SCREEN_CHECK || memcmp(&a->check, &b->check, sizeof(a->check)) == 0)
           && (a->screen != UI_SCREEN_BEAT || memcmp(&a->grid, &b->grid, sizeof(a->grid)) == 0)
           && a->scope_frame == b->scope_frame && a->scope_live == b->scope_live;
}

void screen_get(ui_state_t *s)
{
    taskENTER_CRITICAL(&s_lock);
    *s = s_next;
    taskEXIT_CRITICAL(&s_lock);
}

static void screen_task(void *arg)
{
    (void)arg;
    ui_state_t shown;
    bool drawn = false;
    while (true) {
        ui_state_t now;
        screen_get(&now);
        if (!drawn || !same(&now, &shown)) {
            esp_err_t err = display_frame(draw, &now);
            if (err != ESP_OK) printf("screen: %s\n", esp_err_to_name(err));
            shown = now;
            drawn = true;
        }
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
    }
}

void screen_set(const ui_state_t *s)
{
    taskENTER_CRITICAL(&s_lock);
    s_next = *s;
    taskEXIT_CRITICAL(&s_lock);
}

void screen_init(void)
{
    esp_err_t err = display_init();
    if (err != ESP_OK) {
        printf("screen: %s\n", esp_err_to_name(err));
        return;
    }
    /* Core 1: the scan loop runs on core 0, so a frame (~20-30 ms) can't delay a scan. */
    xTaskCreatePinnedToCore(screen_task, "screen", 4096, NULL, 2, NULL, 1);
}
