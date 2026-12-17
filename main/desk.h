#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The Hercules DJ Control MP3 e2 as the piano's mixing desk (2026-12-17, the user's pick of the
 * layout). The PC bridge reads it and passes its 3-byte MIDI messages down the USB cable
 * (tools/piano_bridge.c, the "DESK" lines); main.c hands each one to desk_event. Its numbers are
 * the ones Mixxx's mapping uses (Hercules-mp3e2-compat.js):
 *   left deck pads 1-4 (notes 1-4)        mute / unmute loop layer 1-4 (as the Layers screen)
 *   right deck pad 1 (note 0x15)          SELECT: the beat on / off
 *   right deck pad 2 (note 0x16)          FROG: the metronome on / off
 *   play (0x0f / 0x23), either deck       RECORD
 *   cue (0x0e / 0x22)                     REPLAY
 *   sync (0x12 / 0x26)                    undo (BLUE BIRD)
 *   volume faders (CC 0x34 left, 0x39)    layer 1, layer 2's level
 *   bass knobs (CC 0x37 left, 0x3c)       layer 3, layer 4's level
 *   crossfader (CC 0x38)                  left = layers 1-2 only, middle = all, right = 3-4 only
 *   jog wheels (CC 0x30 / 0x31, 1 or 0x7f a step)   bend the live keys, back when let go
 * Not used yet: pads 5-8 and right pads 3-8, the other knobs, the pitch encoders. */

#define DESK_LAYERS 4

typedef enum {
    DESK_NONE,
    DESK_LEVELS, /* a layer's level changed: desk_level */
    DESK_MUTE,   /* layer in desk_action_t.layer */
    DESK_RECORD,
    DESK_REPLAY,
    DESK_UNDO,
    DESK_BEAT,
    DESK_METRO,
    DESK_BEND, /* the jog moved: desk_t.bend */
} desk_kind_t;

typedef struct {
    desk_kind_t kind;
    int layer;
} desk_action_t;

typedef struct {
    uint8_t fader[DESK_LAYERS]; /* 0-127; 127 until the desk moves it */
    uint8_t xfade;              /* 0 left .. 127 right; 64 until moved */
    int bend;                   /* pitch bend from the jogs, -8192..8191 */
    int64_t bend_us;            /* the last jog step */
} desk_t;

#define DESK_BEND_STEP    256    /* a jog step: 256 of 8192 = 1/32 of the bend range (12 semitones) */
#define DESK_BEND_IDLE_US 150000 /* no jog step this long: the bend springs back */

void desk_init(desk_t *d);

/* One message from the desk, at now_us. */
desk_action_t desk_event(desk_t *d, const uint8_t msg[3], int64_t now_us);

/* A layer's level from its fader and the crossfader, 0-127. */
uint8_t desk_level(const desk_t *d, size_t layer);

/* True once, when the jogs have been still DESK_BEND_IDLE_US with a bend on: it goes back to 0. */
bool desk_bend_release(desk_t *d, int64_t now_us);
