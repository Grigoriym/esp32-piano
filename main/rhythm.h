#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "midi_out.h"

/* SELECT button: a drum beat for each style button, on the drum channel.
 * SELECT starts the beat of the last style picked, or stops it; a style
 * button while it plays switches the beat at the next bar line, so it stays
 * in time. Under a playing loop the beat starts on the loop's next bar line, at
 * the loop's tempo. Pure: the caller passes the time.
 *
 * A beat is one bar of steps, a lane per drum: 'x' a hit, 'X' an accented
 * hit, '.' nothing. Each hit stops when the next step starts. */
#define RHYTHM_STYLES 8
#define RHYTHM_DRAFT \
    8 /* a ninth, on no button: the beat being made on the keys (the user, 2026-12-20: making
                           * one mustn't change a button's). Empty until then. */
#define RHYTHM_BEATS    9 /* the buttons' and the draft */
#define RHYTHM_LANES    4
#define RHYTHM_DRUMS    10 /* rhythm_drum_note's: every drum a beat can have */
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

/* A beat as bits, one per step, a word per drum (rhythm_drum_note's order): what the user's own beats
 * are (beat_edit.h). loud: the accented ones among hits. It keeps its own tempo, length and loudness
 * wherever it's put (2026-12-20: a beat from the list on any button). Kept in flash as it is: a
 * change here needs the old layout read in beat_store.c. */
#define RHYTHM_NAME    16 /* a beat's name, the 0 included */
#define RHYTHM_BPM_MIN 60
#define RHYTHM_BPM_MAX 200
typedef struct {
    uint32_t hits[RHYTHM_DRUMS];
    uint32_t loud[RHYTHM_DRUMS];
    uint8_t bpm;
    uint8_t steps;          /* 16 or 32 */
    uint8_t from;           /* the style it was made from: its loudness and the order its hits go out */
    char name[RHYTHM_NAME]; /* in the PC's list (docs/beats.html); "": none */
} rhythm_beat_t;

typedef struct {
    bool on;
    size_t style;                    /* the beat playing, RHYTHM_STYLES order (style buttons EF0-EF7) */
    size_t step;                     /* next step, 0..steps-1 */
    int64_t next_us;                 /* when it starts */
    uint16_t sounding;               /* bit per drum: hit not stopped yet */
    uint16_t own_set;                /* bit per style and the draft: own has the user's beat for it */
    rhythm_beat_t own[RHYTHM_BEATS]; /* the user's beats, instead of the toy's */
    uint8_t lock_bpm; /* every beat plays at this tempo: the song on a deck's (deck.h); 0: its own */
    uint8_t
        loop_bpm; /* the same for a beat started under a playing loop: the loop's tempo, until the beat stops */
} rhythm_t;

const rhythm_style_t *rhythm_style(size_t style);

/* The style as it plays: the tempo, length, loudness and lanes' order are the user's own beat's when it has one. */
rhythm_style_t rhythm_now(const rhythm_t *r, size_t style);

/* A bar's steps (every beat is 4/4): the looper, metronome and LEDs count bars, not patterns. */
int rhythm_bar_steps(const rhythm_style_t *s);

/* The beat in plain words for the screen: "Techno", "Breakbeat". */
const char *rhythm_title(size_t style);

/* Drum 0..RHYTHM_DRUMS-1: its General MIDI note, and its name on the screen and in the log ("kick"). */
uint8_t rhythm_drum_note(size_t drum);
const char *rhythm_drum_name(size_t drum);

/* Style's beat as it plays: the user's own, else the toy's. */
void rhythm_beat(const rhythm_t *r, size_t style, rhythm_beat_t *out);

/* Makes beat style's own (NULL, or the same as the toy's: the toy's again). */
void rhythm_set_own(rhythm_t *r, size_t style, const rhythm_beat_t *beat);
bool rhythm_is_own(const rhythm_t *r, size_t style);

/* The step sounding at now_us, 0..steps-1 of the whole pattern; -1: no beat. */
int rhythm_step_at(const rhythm_t *r, int64_t now_us);

/* One step's length in microseconds. */
int64_t rhythm_step_us(const rhythm_style_t *s);

/* Starts style's beat, or stops the beat when it's playing. */
void rhythm_toggle(rhythm_t *r, size_t style, int64_t now_us, midi_send_fn send, void *ctx);

/* Right after rhythm_toggle: the first step the first one at or after from_us on the bars that start at
 * origin_us, so a beat put under a playing song falls in with it instead of starting at the press. */
void rhythm_align(rhythm_t *r, int64_t origin_us, int64_t bar_us, int64_t from_us);

/* The same, but waits for a whole bar: the first step is on the first of those bar lines at or after from_us
 * (SELECT under a playing loop). */
void rhythm_align_bar(rhythm_t *r, int64_t origin_us, int64_t bar_us, int64_t from_us);

/* Style's beat instead of the one playing, on at the same place in the bar; nothing when none plays. */
void rhythm_switch(rhythm_t *r, size_t style);

/* Call often (every scan): sends what is due by now_us. */
void rhythm_tick(rhythm_t *r, int64_t now_us, midi_send_fn send, void *ctx);
