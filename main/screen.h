#pragma once

#include "ui.h"

/* Off the toy since 2026-12-30 (USE_SCREEN in main.c): screen_set and screen_get still carry the tablet's state.
 * The TFT (display.h) showing ui.h's screen. Its own task redraws when the
 * state changes, so the key scan never waits for the screen. */

void screen_init(void);

/* The state to show; cheap, call it every scan. */
void screen_set(const ui_state_t *s);

/* The latest state given to screen_set, for ui_link.c. */
void screen_get(ui_state_t *s);
