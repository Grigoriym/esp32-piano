#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "../main/deck.h"

/* The PC's side of the two decks (main/deck.h), used by tools/piano_bridge.c. It hears every message the
 * toy sends the synth, each with its time on the toy's clock, and keeps the last minutes of the loop
 * layers and the drums. At a song's bar line it takes the loop's last pass out of that, with the sounds and
 * knob settings the channels had when it began, and plays it round and round into the deck's own 16
 * channels of the synth: what was heard is what plays, so nothing about loops, chicks or beats is
 * worked out twice. Pure: the caller gives the time and sends what comes out. */

/* A message for a deck's port. */
typedef void (*deck_out_fn)(void *ctx, int deck, const uint8_t *msg, int len);

void deck_player_init(void);

/* A message that goes to the synth's own port, to sound at at_us. In the order they came. */
void deck_player_heard(int64_t at_us, const uint8_t *msg, int len);

/* An order from the toy; at_us is its time, unwrapped. */
void deck_player_order(const deck_line_t *d, int64_t at_us);

/* Sends what is due by now_us. */
void deck_player_run(int64_t now_us, deck_out_fn out, void *ctx);

/* When the next message is due; INT64_MAX: nothing plays. */
int64_t deck_player_next(void);

/* Everything off and forgotten: the toy restarted, its clock is another one. */
void deck_player_reset(deck_out_fn out, void *ctx);
