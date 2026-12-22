#pragma once

#include <stdbool.h>
#include <stdint.h>

/* The boom box's VOLUME and TONE sliders. Pure (no ESP-IDF), host-tested.
 *
 * Smoothed since 2026-12-22: single readings jumped by up to 90 of 4095 with nobody touching them, over the 2% step,
 * so TONE and the master volume hopped back and forth all evening (the toy log: tone 52, 55, 52, 57...). */
#define SLIDER_RAW    4095
#define SLIDER_STEP   82 /* 2% of the range before a move counts */
#define SLIDER_SMOOTH 8  /* readings, 10 ms apart: ~80 ms behind the hand */

typedef struct {
    int32_t filt; /* smoothed reading, x16 */
    bool primed;
    int at; /* the lever's place as last given out, 0..SLIDER_RAW */
} slider_t;

/* One reading (0..SLIDER_RAW; mid: what the lever in the slot's middle reads, the tracks are log-taper).
 * True when the lever moved: s->at is its new place, the middle at 2048. The ends are always reached. */
bool slider_feed(slider_t *s, int raw, int mid);
