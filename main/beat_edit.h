#pragma once

#include <stddef.h>

#include "rhythm.h"

/* Making a beat on the keys (2026-12-19, the user's ask; tried first in docs/beat-maker.html, layout B):
 * with the TAPE/RADIO switch on RADIO, keys 1-16 switch the picked drum's 16 steps on and off and
 * keys 17-25 pick the drum. Timing doesn't matter: the beat plays the steps. Pure, host-tested.
 *
 * It changes RHYTHM_DRAFT, a beat of its own on no button (until 2026-12-20 the style button's): a beat goes
 * on a button only from the PC's page. main.c keeps them all over a power-off (beat_store.h). One step back with the undo key, pressed again forward. */
#define BEAT_EDIT_STEPS        16 /* keys 1-16 (0-15 here) */
#define BEAT_EDIT_KEY_DRUM     16 /* keys 17-25: rhythm_drum_t order */
#define BEAT_EDIT_KEY_BAR      25 /* key 26: the other bar of a two-bar beat */
#define BEAT_EDIT_KEY_KEEP     26 /* key 27: into the PC's list (docs/beats.html) */
#define BEAT_EDIT_KEY_RUMBLE   27 /* key 28: the 10th drum; key 26 was taken when it came */
#define BEAT_EDIT_KEY_UNDO     29 /* key 30 */
#define BEAT_EDIT_KEY_ORIGINAL 30 /* key 31: the draft from the style button's beat */
#define BEAT_EDIT_KEY_EMPTY    31 /* key 32 */

typedef struct {
    size_t button;     /* the last style button, for key 31 */
    int drum;          /* the picked one, rhythm_drum_t */
    int bar;           /* 0 or 1: which bar the step keys are */
    bool can_undo;     /* before holds undo_style's beat as it was */
    size_t undo_style; /* */
    bool undo_own;
    rhythm_beat_t before;
} beat_edit_t;

typedef enum {
    BEAT_EDIT_NONE,    /* a key without a job */
    BEAT_EDIT_PICKED,  /* a drum: play it once */
    BEAT_EDIT_BAR,     /* the other bar */
    BEAT_EDIT_CHANGED, /* style's beat is different now */
    BEAT_EDIT_KEEP,    /* the PC should keep style's beat */
} beat_edit_result_t;

/* The bar the step keys are for style's beat (0 for a one-bar beat). */
int beat_edit_bar(const beat_edit_t *e, const rhythm_t *r, size_t style);

/* Key 0-31 pressed, for style's beat in r. */
beat_edit_result_t beat_edit_key(beat_edit_t *e, rhythm_t *r, size_t style, size_t key);

/* The Metro tempo knob on RADIO: style's beat at bpm (held within the range). again: the same turn of the
 * knob goes on, so the undo key takes the whole turn back. False: it had that tempo. */
bool beat_edit_tempo(beat_edit_t *e, rhythm_t *r, size_t style, int bpm, bool again);

/* A beat from the PC's list for style (NULL: the toy's own again); the undo key takes it back. */
void beat_edit_put(beat_edit_t *e, rhythm_t *r, size_t style, const rhythm_beat_t *beat);
