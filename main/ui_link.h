#pragma once

/* Sends what the screen shows (screen.h's state) down the USB cable, as ui_wire.h's packets, for a second
 * screen on the tablet. A task of its own on core 1: the scan never waits for it. */
void ui_link_init(void);
