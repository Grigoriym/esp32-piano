/*
 * The 8 chicks are effects on the live keys (2026-11-06, the user's ask; they
 * played drums before). Pure (no ESP-IDF), host-tested.
 *
 * Every chick is a switch: a press turns it on, the next off (2026-12-17, the user's ask: Rise, Tape
 * and Stutter were one-shots or held, Hold barely audible; they became Pump, Gate, Sub and Chord).
 * Top row (chicks 1-4, from the left as the user counts them):
 *   Echo     each note comes back fx_echo_repeats() times, each fx_echo_decay() % of the one before, a dotted
 *            8th apart (on FX_ECHO_CH); how much: f->echo, FX_ECHO_LEVEL (its pot became Detune, 2026-11-09, then Glide)
 *   Chord    each key plays a triad: its note, the 3rd and the 5th above in A minor (fx_chord); a note
 *            outside the scale (the piano after RESET) a major triad
 *   Octave   each key plays an octave higher too
 *   Arp      held keys play one at a time, lowest to highest, on every 16th of the grid
 * Bottom row (chicks 5-8, from the left):
 *   Pump     the keys duck on every beat and swell back (a sidechain): CC11 on KEY_CH, f->keys (the Keys
 *            knob) times fx_pump_level(); a layer closed with it on keeps pumping (main.c layers_pump:
 *            CC11 on its channels from its Keys level, looper.keys; 2026-12-17, the user: "why is pump not recorded?")
 *   Gate     the held keys sound only the first half of every 16th: held notes and chords become stabs
 *   Sub      each key plays an octave lower too (its root only, under a Chord)
 *   Wide     two copies of each note, 12 cents either way: made by the PC's synth (MIXER_WIDE_CC, tools/chicco_synth.c),
 *            so a layer keeps it (2026-12-22, the user: "strange not to record all effects"; until then the copies
 *            were notes on two more channels, and the loop had none left for them)
 * The looper records the notes they make (take.h: Echo, Chord, Octave, Arp, Gate, Sub; Pump and Wide as the
 * layer's setting, main.c). The grid is the beat's while it plays, else the metronome's (main.c, every scan).
 * main.c copies every control and program change on KEY_CH to Echo's channel, so it follows the sound, the
 * volume, the keys' fader, the filter and the reverb.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "midi_out.h"

#define FX_ECHO_CH    10    /* MIDI channel 11 */
#define FX_BEND_RANGE 12    /* semitones, set by RPN 0 on the keys', DEMO's, the loop's and Echo's channels */
#define FX_ECHO_MAX   8     /* repeats at the Echo pot's top */
#define FX_ECHO_LEVEL 64    /* the Echo pot's level before it is read */
#define FX_ECHO_STEPS 3     /* a dotted 8th */
#define FX_PUMP_US    25000 /* Pump sends its level at most this often (only when it changed) */
#define FX_PUMP_LOW   20    /* Pump's level on the beat, % of the Keys knob */
#define FX_PUMP_BACK  70    /* ... back to full at this % of the beat */
#define FX_STEP_US    125000 /* a 16th when there is no grid: 120 bpm */
#define FX_QUEUE      256

typedef enum { FX_ECHO, FX_CHORD, FX_OCTAVE, FX_ARP, FX_PUMP, FX_GATE, FX_SUB, FX_WIDE, FX_COUNT } fx_kind_t;

typedef struct {
    int64_t t_us;
    uint8_t msg[3];
} fx_event_t;

typedef struct {
    bool on[FX_COUNT]; /* the switches */
    int64_t grid_origin_us,
        sixteenth_us; /* 16th lines for Arp, Gate and Pump; 0: FX_STEP_US from the press */
    uint8_t echo;     /* the Echo pot's level, 0-127 */
    uint8_t keys;     /* the Keys knob (main.c, every scan): Pump's full level */
    int pump_sent;    /* the CC11 Pump sent last; -1 none */
    int64_t pump_sent_us;
    bool restore_keys;    /* Pump just went off: main.c sends the Keys knob's CC11 again */
    uint8_t held[16];     /* keys held, bit per note */
    uint8_t vel[128];     /* each note's velocity as pressed */
    uint8_t sounding[16]; /* notes on KEY_CH from the keys (not their copies) */
    uint8_t doubled[16], chorded[16], subbed[16], echoed[16]; /* per sounding note: its copies */
    uint8_t playing[2][128]; /* note ons not yet ended, per note: KEY_CH, Echo */
    int arp_note;            /* sounding from Arp; -1 none */
    int64_t next_step_us;    /* Arp: the next 16th; 0: not running */
    bool gate_was_open;      /* Gate: open at the last tick (the first half of a 16th) */
    fx_event_t q[FX_QUEUE];  /* echoes still to send, by time */
    size_t nq;
} fx_t;

void fx_init(fx_t *f);

/* Echo at the Echo pot's level: 1 to FX_ECHO_MAX repeats, each 40% to 90% of the one before. */
int fx_echo_repeats(uint8_t level);
int fx_echo_decay(uint8_t level);

/* "Echo", "Hold" ... for the log and the screen. */
const char *fx_name(fx_kind_t kind);

/* The pitch bend range on the channels: at boot and when the PC link comes up. */
void fx_setup(midi_send_fn send, void *ctx);

/* Wide on or off, to the synth: at the switch, RESET and when the PC link comes up. */
void fx_send_wide(const fx_t *f, midi_send_fn send, void *ctx);

/* The 16th lines (origin_us, sixteenth_us apart); sixteenth_us 0: none. */
void fx_set_grid(fx_t *f, int64_t origin_us, int64_t sixteenth_us);

/* A chick pressed or let go. */
void fx_button(fx_t *f, fx_kind_t kind, bool down, int64_t now_us, midi_send_fn send, void *ctx);

/* A note on or off the keys play on KEY_CH: sent through the effects. */
void fx_key(fx_t *f, const uint8_t *msg, size_t len, int64_t now_us, midi_send_fn send, void *ctx);

/* Chord's two notes above n (A minor's 3rd and 5th, or a major triad off the scale); 0 where none fits. */
void fx_chord(uint8_t n, uint8_t out[2]);

/* Pump's level (0-100 %) at t: FX_PUMP_LOW on each beat line, back to 100 at FX_PUMP_BACK % of the beat. */
int fx_pump_level(const fx_t *f, int64_t t);

/* Call often (every scan): echoes, Arp and Gate steps, Pump. */
void fx_tick(fx_t *f, int64_t now_us, midi_send_fn send, void *ctx);

/* RESET: every effect off. */
void fx_reset(fx_t *f, midi_send_fn send, void *ctx);
