#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "matrix.h"
#include "midi_out.h"

/* What each crossing of the grid is and what it plays (docs/MATRIX.md,
 * docs/cheatsheet.html). Pure: no ESP-IDF.
 *
 * Keys (rows AB0-AB3, key = row * 8 + col + 1) play notes on channel 1, key 1
 * = F3, TEMPO+/- shift them by an octave. The 8 style buttons pick an
 * instrument, the animals play drums on channel 10, the chicks are effects (fx.h, since
 * 2026-11-06; they played drums before), VOLUME+/- send
 * CC7, RESET sends all notes off and restores the defaults. DEMO is left to
 * the caller (KEYMAP_DEMO), and so are RECORD and REPLAY (looper.h) and
 * SELECT (rhythm.h: the drum beat of the last style button, k->style). A style button
 * changes only the keys' sound while a beat plays (the user, 2026-11-06: switching the
 * beat too moved it off a playing loop); SELECT off and on starts the new one.
 *
 * EDM mode (any style button since 2026-12-17, until RESET): the keys play only
 * the notes of A natural minor, 7 keys an octave, so no key sounds wrong, and
 * the drum channel plays EDM_KIT (after RESET: kit 0, the piano chromatic). */
#define KEY_CH        0
#define DRUM_CH       9
#define LOOP_CH       2 /* the looper's keys (DEMO_CH is 1), its first layer */
#define LOOP_CHANNELS 4 /* one per looper layer: LOOP_CH..LOOP_CH+3 */
/* Each layer's Echo repeats on a channel of their own, MIDI 7, 8, 14, 15 (2026-12-16: on the layer's
 * channel an echo over its still-held key would cut it short, so those echoes were left out). */
#define LOOP_ECHO_CH(layer) ((uint8_t)((layer) < 2 ? 6 + (layer) : 11 + (layer)))
#define BASE_NOTE           53 /* key 1 = F3: the black keys start with a group of three */
#define VELOCITY            100
#define EDM_VELOCITY        55  /* the saw lead is loud: the beat should lead */
#define DEFAULT_VOLUME      127 /* max: what RESET and boot give */
#define MAX_OCTAVE          2
#define DEFAULT_STYLE       7 /* BLUES: SELECT's beat before a style button is pressed (the keys stay piano) */
#define EDM_STYLE           3 /* DISCO: EDM mode (every style button since 2026-12-17), the keys play A natural minor */
#define EDM_STYLE_2         2  /* NEW AGE (MARCH until 2026-12-17): EDM mode too, with a breakbeat */
#define EDM_STYLE_3         0  /* SLOW ROCK: EDM mode too, with a techno beat */
#define EDM_STYLE_4         1  /* ROCK: EDM mode too, dubstep: the growl bass, a half-time beat */
#define EDM_KIT             30 /* drum program in EDM mode: tools/gen_edm_kit_sf2.py on the PC */
#define SCALE_ROOT          33 /* EDM mode: key 1 = A1, then one key per scale step (key 8 = A2) */

typedef struct {
    int octave;                   /* -MAX_OCTAVE..MAX_OCTAVE */
    int volume;                   /* 0..127 */
    uint8_t program;              /* the keys' instrument */
    size_t style;                 /* last style button, EF0-EF7 */
    bool edm;                     /* a style button pressed since boot or RESET: keys in A minor, softer */
    uint8_t key_note[4 * N_COLS]; /* note sent for each held key, so its note off matches */
    size_t fx;                    /* KEYMAP_FX: the effect, fx.h's order = chick 1-8 */
    bool fx_down;
    bool beat_on; /* set by the caller: while the beat plays, a style button leaves its drum kit alone */
    uint8_t layer_level
        [LOOP_CHANNELS]; /* each loop layer's level under the master, 127: the desk's faders until 2026-12-22 */
} keymap_t;

typedef enum {
    KEYMAP_NONE,
    KEYMAP_DEMO,         /* DEMO pressed */
    KEYMAP_RESET,        /* RESET pressed (its MIDI is already sent) */
    KEYMAP_RECORD,       /* RECORD pressed */
    KEYMAP_REPLAY,       /* REPLAY pressed */
    KEYMAP_SELECT,       /* SELECT pressed */
    KEYMAP_STYLE,        /* a style button pressed (its program change is already sent) */
    KEYMAP_METRO,        /* FROG pressed: the metronome (metronome.h) */
    KEYMAP_UNDO,         /* BLUE BIRD pressed: drop the last loop layer (looper_undo) */
    KEYMAP_FX,           /* a chick pressed or let go: effect k->fx (fx.h's order = chicks 1-8), k->fx_down */
    KEYMAP_METRO_LOUDER, /* VOLUME + (2026-12-17: the metronome's volume; the master is the boom box slider) */
    KEYMAP_METRO_QUIETER, /* VOLUME - */
} keymap_action_t;

void keymap_init(keymap_t *k);

/* "key 14", "DEMO", "chick 8"; "?" for an unused crossing. */
void keymap_name(size_t r, size_t c, char *buf, size_t len);

/* A style button's name, "SLOW ROCK": the screen shows the last one pressed (k->style). */
const char *keymap_button_name(size_t style);

/* "Piano", "Synth": the instrument a program number stands for; "?" if none. */
const char *keymap_program_name(uint8_t program);

/* Every style button (2026-12-17): the keys in A minor, softer, the EDM drum kit. */
bool keymap_is_edm(size_t style);

/* The drum kit a style's beat plays: EDM_KIT in EDM mode, else 0. */
uint8_t keymap_kit(size_t style);

/* The note key (0..31) plays right now, octave included. */
uint8_t keymap_key_note(const keymap_t *k, size_t key);

/* A press or release at (r, c): sends its MIDI. */
/* Sets the loop layers' levels under the master volume (the desk's faders): CC7 = volume * level / 127. */
void keymap_set_layer_levels(keymap_t *k, const uint8_t level[LOOP_CHANNELS], midi_send_fn send, void *ctx);

/* Sets the master volume (CC7 on every channel but the metronome's): the boom box's VOLUME slider. */
void keymap_set_volume(keymap_t *k, int volume, midi_send_fn send, void *ctx);

keymap_action_t keymap_event(keymap_t *k, size_t r, size_t c, bool down, midi_send_fn send, void *ctx);
