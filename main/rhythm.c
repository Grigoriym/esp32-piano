#include "rhythm.h"

#include <stdio.h>

#include "keymap.h"

/* General MIDI drum notes. */
#define KICK      36
#define SIDESTICK 37
#define SNARE     38
#define CLAP      39
#define LOW_TOM   41
#define HAT       42
#define OPEN_HAT  46
#define RIDE      51
#define AGOGO_HI  67
#define AGOGO_LO  68
#define MARACAS   70
/* In the EDM kit (tools/gen_edm_kit_sf2.py) only: */
#define HI_TOM  48
#define TAMB    54
#define COWBELL 56
#define CLAVES  75

/* Style buttons' order. Hand-aligned so a beat's lanes line up step by step. */
// clang-format off
static const rhythm_style_t STYLES[RHYTHM_STYLES] = {
    {"TECHNO", 130, 4, 16, { /* EDM mode too (SLOW ROCK button), 2026-11-05 */
        {KICK,      "X...X...X...X..."},
        {CLAP,      "....X.......X..."},
        {HAT,       "xx.xxx.xxx.xxx.x"}, /* 16ths, but not over the open hat: it would cut it */
        {OPEN_HAT,  "..x...x...x...x."}},
        110, 127},
    {"DUBSTEP", 140, 4, 16, { /* half-time: one big snare a bar (ROCK button, EDM mode), 2026-11-05 */
        {KICK,      "X.........X....."},
        {SNARE,     "........X......."},
        {CLAP,      "........X......."}, /* with the snare: the one heavy hit */
        {HAT,       "x.x.x.x.x.x.x.x."}},
        110, 127},
    {"BREAKS", 124, 4, 16, { /* breakbeat, EDM mode too (NEW AGE button since 2026-12-17, was MARCH) */
        {KICK,      "X.....X...X....."},
        {CLAP,      "....X.......X..."},
        {HAT,       "x.xxx.x.x.xxx.x."},
        {OPEN_HAT,  "..............x."}},
        110, 127},
    {"MONDAY", 130, 4, 32, { /* 80s drum machine, two bars: the kick stutters in 16ths at the end (DISCO button,
                            * the user's pick "A" of three, 2026-12-17, after "something like Blue Monday") */
        {KICK,      "X...X...X...X...X...X...X...XXXX"},
        {SNARE,     "....X.......X.......X.......X..."},
        {OPEN_HAT,  "..x...x...x...x...x...x...x....."},
        {HAT,       "x.x.x.x.x.x.x.x.x.x.x.x.x.x....."}},
        105, 127},
    {"INDUSTRIAL", 150, 4, 16, { /* a rolling snare, accented hats (MARCH button, 2026-12-17) */
        {KICK,      "X...X...X...X..."},
        {SNARE,     "....X..x....X.xx"},
        {HAT,       "XxxxXxxxXxxxXxxx"},
        {OPEN_HAT,  "..x...x...x...x."}},
        105, 127},
    {"BROKEN", 132, 4, 16, { /* the kick skips, toms between (WALTZ button, 2026-12-17; was BALKAN) */
        {KICK,      "X...X...X..XX..."},
        {CLAP,      "....X.......X..."},
        {HAT,       "xxxxxxxxxxxxxxxx"},
        {HI_TOM,    "..x....x..x...x."}},
        110, 127},
    {"DETROIT", 128, 4, 16, { /* a cowbell figure (SAMBA button, 2026-12-17; was the samba) */
        {KICK,      "X...X...X...X..."},
        {CLAP,      "....X.......X..."},
        {OPEN_HAT,  "..x...x...x...x."},
        {COWBELL,   "x..x..x...x..x.."}},
        105, 127},
    {"MINIMAL", 125, 4, 16, { /* sparse: claves, tambourine (BLUES button, 2026-12-17; was the blues shuffle) */
        {KICK,      "X...X...X...X..."},
        {CLAVES,    "...x..x.....x..."},
        {TAMB,      "..x...x...x...x."},
        {HAT,       "x.xx.xx.x.xx.xx."}},
        95, 120},
};
// clang-format on

const rhythm_style_t *rhythm_style(size_t style)
{
    return &STYLES[style];
}

int rhythm_bar_steps(const rhythm_style_t *s)
{
    return 4 * s->steps_per_beat;
}

const char *rhythm_title(size_t style)
{
    /* The screen's words for the beats, STYLES order (2026-12-17: "BREAKS" told the user nothing). */
    static const char *const TITLES[RHYTHM_STYLES] = {
        "Techno", "Dubstep", "Breakbeat", "Eighties", "Industrial", "Broken toms", "Detroit", "Minimal",
    };
    return style < RHYTHM_STYLES ? TITLES[style] : "?";
}

const char *rhythm_drum_name(uint8_t note)
{
    switch (note) {
        case KICK: return "kick";
        case SIDESTICK: return "rim";
        case SNARE: return "snare";
        case CLAP: return "clap";
        case LOW_TOM: return "tom";
        case HAT: return "hat";
        case OPEN_HAT: return "open";
        case RIDE: return "ride";
        case AGOGO_HI:
        case AGOGO_LO: return "bell";
        case MARACAS: return "shake";
        case HI_TOM: return "tom";
        case TAMB: return "tamb";
        case COWBELL: return "bell";
        case CLAVES: return "click";
        default: return "drum";
    }
}

uint32_t rhythm_lane_mask(const rhythm_style_t *s, size_t lane)
{
    uint32_t mask = 0;
    if (lane >= RHYTHM_LANES || !s->lane[lane].note) return 0;
    for (size_t i = 0; i < s->steps && i < 32; i++) {
        if (s->lane[lane].hits[i] != '.') mask |= 1u << i;
    }
    return mask;
}

int64_t rhythm_step_us(const rhythm_style_t *s)
{
    return 60000000LL / ((int64_t)s->bpm * s->steps_per_beat);
}

static void midi3(midi_send_fn send, void *ctx, uint8_t status, uint8_t note, uint8_t velocity)
{
    uint8_t msg[3] = {status, note, velocity};
    send(msg, 3, NULL, ctx);
}

/* Note offs for the hits of the last step. */
static void stop_hits(rhythm_t *r, midi_send_fn send, void *ctx)
{
    const rhythm_style_t *s = &STYLES[r->style];
    for (size_t i = 0; i < RHYTHM_LANES; i++) {
        if (r->sounding & (1u << i)) midi3(send, ctx, 0x80 | DRUM_CH, s->lane[i].note, 0);
    }
    r->sounding = 0;
}

static void log_style(const char *verb, size_t style, midi_send_fn send, void *ctx)
{
    char what[40];
    snprintf(what, sizeof(what), "beat %s %s (%u bpm)", verb, STYLES[style].name, STYLES[style].bpm);
    send(NULL, 0, what, ctx);
}

void rhythm_toggle(rhythm_t *r, size_t style, int64_t now_us, midi_send_fn send, void *ctx)
{
    stop_hits(r, send, ctx);
    r->on = !r->on;
    if (r->on) {
        r->style = style;
        r->step = 0;
        r->next_us = now_us;
        log_style("start", style, send, ctx);
    } else {
        send(NULL, 0, "beat stop", ctx);
    }
}

void rhythm_tick(rhythm_t *r, int64_t now_us, midi_send_fn send, void *ctx)
{
    if (!r->on || now_us < r->next_us) return;
    stop_hits(r, send, ctx);
    const rhythm_style_t *s = &STYLES[r->style];
    for (size_t i = 0; i < RHYTHM_LANES; i++) {
        if (!s->lane[i].note) continue;
        char hit = s->lane[i].hits[r->step];
        if (hit == '.') continue;
        midi3(send, ctx, 0x90 | DRUM_CH, s->lane[i].note, hit == 'X' ? s->accent : s->velocity);
        r->sounding |= (uint8_t)(1u << i);
    }
    r->next_us += rhythm_step_us(s);
    r->step = (r->step + 1) % s->steps;
}
