#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "midi_out.h"

/* SELECT button: a drum beat for each style button, on the drum channel.
 * SELECT starts the beat of the last style picked, or stops it; a style
 * button while it plays switches the beat at the next bar line, so it stays
 * in time. Pure: the caller passes the time.
 *
 * A beat is one bar of steps, a lane per drum: 'x' a hit, 'X' an accented
 * hit, '.' nothing. Each hit stops when the next step starts. */
#define RHYTHM_STYLES   8
#define RHYTHM_LANES    4
#define RHYTHM_VELOCITY 70 /* most beats; under the keys and drum pads (100), so they are heard over it */
#define RHYTHM_ACCENT   90

typedef struct {
    const char *name;
    uint8_t bpm;
    uint8_t steps_per_beat;
    uint8_t steps; /* the whole pattern: one bar, or two (MONDAY: its kick roll every second bar) */
    struct {
        uint8_t note; /* General MIDI drum note, 0: lane unused */
        const char *hits;
    } lane[RHYTHM_LANES];
    uint8_t velocity, accent; /* 'x' and 'X' */
} rhythm_style_t;

typedef struct {
    bool on;
    size_t style;     /* the beat playing, RHYTHM_STYLES order (style buttons EF0-EF7) */
    size_t step;      /* next step, 0..steps-1 */
    int64_t next_us;  /* when it starts */
    uint8_t sounding; /* bit per lane: hit not stopped yet */
} rhythm_t;

const rhythm_style_t *rhythm_style(size_t style);

/* A bar's steps (every beat is 4/4): the looper, metronome and LEDs count bars, not patterns. */
int rhythm_bar_steps(const rhythm_style_t *s);

/* The beat in plain words for the screen: "Techno", "Breakbeat". */
const char *rhythm_title(size_t style);

/* "kick", "clap": a short name for a lane's drum note; "drum" if unknown. */
const char *rhythm_drum_name(uint8_t note);

/* Bit per step where lane hits; 0 for an unused lane. */
uint32_t rhythm_lane_mask(const rhythm_style_t *s, size_t lane);

/* One step's length in microseconds. */
int64_t rhythm_step_us(const rhythm_style_t *s);

/* Starts style's beat, or stops the beat when it's playing. */
void rhythm_toggle(rhythm_t *r, size_t style, int64_t now_us, midi_send_fn send, void *ctx);

/* Call often (every scan): sends what is due by now_us. */
void rhythm_tick(rhythm_t *r, int64_t now_us, midi_send_fn send, void *ctx);
