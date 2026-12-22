#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "midi_out.h"

/* What the looper records of the live keys: the notes the chicks' effects play
 * (the user, 2026-11-08: a take with Echo and Octave played back without them).
 * Pure (no ESP-IDF), host-tested.
 *
 * main feeds it everything fx sends; it passes on the notes on KEY_CH (the keys, Chord, Octave,
 * Arp, Gate, Sub) and on FX_ECHO_CH (Echo's repeats), each on its own channel (the looper
 * puts the echoes on the layer's echo channel, LOOP_ECHO_CH), and turns Hold (CC64 on
 * KEY_CH, the Hold chick until 2026-12-17) into late note offs on both: a layer has no pedal. Wide
 * and Pump are not passed on: they are settings of the whole layer (main.c, when it closes).
 *
 * One note from two sources on a channel (a key and Octave's copy) is one note: a second
 * note on retriggers it (off, then on) and it ends with the last note off. Until
 * 2026-12-16 the echoes shared the keys' channel, so an echo over its still-held key was
 * left out (it would have cut the held note): held notes recorded without their echoes. */
typedef struct {
    uint8_t on[2][128];  /* note ons not yet ended, per note: keys, echoes */
    uint8_t hung[2][16]; /* bit per note: ended while Hold was down, off still to send */
    bool pedal;
} take_t;

void take_init(take_t *t);

/* One message fx sent; out gets what the looper should record. */
void take_msg(take_t *t, const uint8_t *msg, size_t len, midi_send_fn out, void *ctx);
