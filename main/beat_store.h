#pragma once

#include "rhythm.h"

/* The user's own beats (beat_edit.h) in the ESP32's flash (NVS), so they're there after a power-off. */

/* Loads them into r, at boot. */
void beat_store_load(rhythm_t *r);

/* Saves style's beat, or forgets it when it's the toy's own again. Stops both cores for some
 * milliseconds while the flash is written: call it when the keys have been quiet. */
void beat_store_save(const rhythm_t *r, size_t style);
