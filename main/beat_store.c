#include "beat_store.h"

#include <stdio.h>
#include <string.h>

#include "nvs.h"
#include "nvs_flash.h"

#define SPACE "beats"

static bool ready;

static void key_of(size_t style, char key[8])
{
    snprintf(key, 8, "beat%u", (unsigned)style);
}

/* The layout until 2026-12-20's Rumble: nine drums. */
typedef struct {
    uint32_t hits[9];
    uint32_t loud[9];
    uint8_t bpm, steps, from;
    char name[RHYTHM_NAME];
} nine_t;

static bool load(nvs_handle_t h, const char *key, rhythm_beat_t *b)
{
    size_t len = sizeof(*b);
    if (nvs_get_blob(h, key, b, &len) != ESP_OK) return false;
    if (len == sizeof(*b)) return true;
    nine_t old;
    if (len != sizeof(old)) return false;
    memcpy(&old, b, sizeof(old));
    memset(b, 0, sizeof(*b));
    memcpy(b->hits, old.hits, sizeof(old.hits));
    memcpy(b->loud, old.loud, sizeof(old.loud));
    b->bpm = old.bpm;
    b->steps = old.steps;
    b->from = old.from;
    memcpy(b->name, old.name, sizeof(old.name));
    return true;
}

void beat_store_load(rhythm_t *r)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        err = nvs_flash_init();
    }
    ready = err == ESP_OK;
    if (!ready) {
        printf("own beats: no flash store (%s)\n", esp_err_to_name(err));
        return;
    }
    int n = 0;
    nvs_handle_t h;
    if (nvs_open(SPACE, NVS_READONLY, &h) == ESP_OK) { /* fails until the first save */
        for (size_t s = 0; s < RHYTHM_STYLES; s++) {
            char key[8];
            rhythm_beat_t b;
            key_of(s, key);
            if (!load(h, key, &b)) continue;
            rhythm_set_own(r, s, &b);
            n++;
        }
        nvs_close(h);
    }
    printf("own beats: %d loaded\n", n);
}

void beat_store_save(const rhythm_t *r, size_t style)
{
    if (!ready) return;
    char key[8];
    key_of(style, key);
    nvs_handle_t h;
    esp_err_t err = nvs_open(SPACE, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        if (rhythm_is_own(r, style)) {
            rhythm_beat_t b;
            rhythm_beat(r, style, &b);
            err = nvs_set_blob(h, key, &b, sizeof(b));
        } else {
            err = nvs_erase_key(h, key);
            if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
        }
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    printf("own beats: %s %s\n", rhythm_style(style)->name, err == ESP_OK ? "saved" : esp_err_to_name(err));
}
