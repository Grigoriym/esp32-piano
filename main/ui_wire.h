#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ui.h"

/* The screen's values (ui_state_t) as bytes, so another screen can draw the same picture: the toy sends
 * them down the USB cable (ui_link.c), tools/piano_bridge.c passes each packet on as one UDP datagram to
 * 127.0.0.1:UI_WIRE_PORT, and the tablet's sender (../galaxy-tab-p1000/dash/remote) reads them. Pure: no
 * ESP-IDF, compiled on the PC too (host-tested in test/test_ui_wire.c).
 *
 * The state goes in parts, a packet each, all under UI_WIRE_MAX bytes so a note never waits long behind one:
 *   byte 0: UI_WIRE_VERSION
 *   byte 1: the part (ui_wire_part_t), + UI_WIRE_MORE when another packet of the same picture follows
 *   the rest: the part's values, numbers big endian
 * A part goes when it changed, and all of them once a second, whichever page the piano shows. Each stands alone:
 * a lost one is made up for within a second. The Spectrum's part comes from the bridge, not the toy: its values
 * start on the PC (tools/scope.py).
 *
 * A new ui_state_t field goes here too; a changed layout needs a new UI_WIRE_VERSION. */
#define UI_WIRE_PORT    21931
#define UI_WIRE_VERSION 1
#define UI_WIRE_MAX     96   /* a packet, the 2 bytes of header included */
#define UI_WIRE_TEXT    40   /* a text's longest, without the ending 0; longer is cut */
#define UI_WIRE_MORE    0x80 /* in byte 1 */

/* In the order they go: MAIN last, so the screen turns only when its values are there. */
typedef enum {
    UI_WIRE_BUTTON,
    UI_WIRE_SOUND,
    UI_WIRE_BEAT,
    UI_WIRE_LAYER1,
    UI_WIRE_LAYER2,
    UI_WIRE_LAYER3,
    UI_WIRE_LAYER4,
    UI_WIRE_DECK_NOTE,
    UI_WIRE_KEYS,
    UI_WIRE_DEBUG,
    UI_WIRE_CHECK,
    UI_WIRE_GRID,
    UI_WIRE_SCOPE,
    UI_WIRE_MAIN,
    UI_WIRE_PARTS,
} ui_wire_part_t;

/* ---- Sending ---- */
typedef struct {
    uint8_t pkt[UI_WIRE_PARTS][UI_WIRE_MAX]; /* each part as last sent, or waiting */
    uint8_t len[UI_WIRE_PARTS];              /* 0: never sent */
    uint32_t waiting;                        /* bit per part */
} ui_wire_tx_t;

void ui_wire_tx_init(ui_wire_tx_t *t);

/* Takes a new state: what differs from the last one waits to go; all: every part.
 * All but the Spectrum's, see ui_wire_scope. */
void ui_wire_put(ui_wire_tx_t *t, const ui_state_t *s, bool all);

/* The next waiting packet into out; its length, 0 when none is left. */
size_t ui_wire_next(ui_wire_tx_t *t, uint8_t out[UI_WIRE_MAX]);

/* The Spectrum's packet into out, returns its length: levels 0..63, bass first; frame changes with each new
 * picture; live: false when none came in the last second. */
size_t ui_wire_scope(uint8_t out[UI_WIRE_MAX], const uint8_t levels[UI_SCOPE_N], uint32_t frame, bool live);

/* ---- Receiving ---- */
typedef struct {
    ui_state_t s;                   /* draw this: ui_render(c, &rx.s) */
    char text[7][UI_WIRE_TEXT + 1]; /* s's names point in here: don't copy or move this struct */
    uint32_t seen;                  /* bit per part that came */
} ui_wire_rx_t;

typedef enum {
    UI_WIRE_BAD,  /* not a packet of this version; nothing changed */
    UI_WIRE_WAIT, /* taken; more of this picture follows, or the first full set isn't here yet (< 1 s) */
    UI_WIRE_DRAW, /* taken; s is whole: draw it */
} ui_wire_result_t;

void ui_wire_rx_init(ui_wire_rx_t *r);
ui_wire_result_t ui_wire_read(ui_wire_rx_t *r, const uint8_t *pkt, size_t len);
