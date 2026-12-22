#include "rhythm.h"

#include <stdio.h>
#include <string.h>

#include "keymap.h"

/* General MIDI drum notes. */
#define RUMBLE   35 /* the EDM kit's: the low roll between a hard techno's kicks (2026-12-20) */
#define KICK     36
#define SNARE    38
#define CLAP     39
#define HAT      42
#define OPEN_HAT 46
/* In the EDM kit (tools/gen_edm_kit_sf2.py) only: */
#define HI_TOM  48
#define TAMB    54
#define COWBELL 56
#define CLAVES  75

/* Style buttons' order. Hand-aligned so a beat's lanes line up step by step. */
// clang-format off
static const rhythm_style_t STYLES[RHYTHM_BEATS] = {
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
    {"DRAFT", 130, 4, 16, { /* RHYTHM_DRAFT: nothing yet */
        {KICK,      "................"}},
        110, 127},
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
    static const char *const TITLES[RHYTHM_BEATS] = {
        "Techno",      "Dubstep", "Breakbeat", "Eighties", "Industrial",
        "Broken toms", "Detroit", "Minimal",   "New beat",
    };
    return style < RHYTHM_BEATS ? TITLES[style] : "?";
}

static const struct {
    uint8_t note;
    const char *name;
} DRUMS[RHYTHM_DRUMS] = {{KICK, "kick"},     {SNARE, "snare"},  {CLAP, "clap"}, {HAT, "hat"},
                         {OPEN_HAT, "open"}, {HI_TOM, "tom"},   {TAMB, "tamb"}, {COWBELL, "bell"},
                         {CLAVES, "claves"}, {RUMBLE, "rumble"}};

uint8_t rhythm_drum_note(size_t drum)
{
    return drum < RHYTHM_DRUMS ? DRUMS[drum].note : 0;
}

const char *rhythm_drum_name(size_t drum)
{
    return drum < RHYTHM_DRUMS ? DRUMS[drum].name : "?";
}

/* The drum a note is; RHYTHM_DRUMS if none. */
static size_t drum_of(uint8_t note)
{
    size_t d = 0;
    while (d < RHYTHM_DRUMS && DRUMS[d].note != note) d++;
    return d;
}

static void toys_beat(size_t style, rhythm_beat_t *out)
{
    const rhythm_style_t *s = &STYLES[style];
    memset(out, 0, sizeof(*out));
    out->bpm = s->bpm;
    out->steps = s->steps;
    out->from = style < RHYTHM_STYLES ? (uint8_t)style : 0;
    for (size_t l = 0; l < RHYTHM_LANES; l++) {
        size_t d = drum_of(s->lane[l].note);
        if (d == RHYTHM_DRUMS) continue;
        for (size_t i = 0; i < s->steps; i++) {
            if (s->lane[l].hits[i] != '.') out->hits[d] |= 1ul << i;
            if (s->lane[l].hits[i] == 'X') out->loud[d] |= 1ul << i;
        }
    }
}

bool rhythm_is_own(const rhythm_t *r, size_t style)
{
    return r->own_set & (1u << style);
}

void rhythm_beat(const rhythm_t *r, size_t style, rhythm_beat_t *out)
{
    if (rhythm_is_own(r, style)) {
        *out = r->own[style];
    } else {
        toys_beat(style, out);
    }
}

/* The name doesn't count. */
static bool same_beat(const rhythm_beat_t *a, const rhythm_beat_t *b)
{
    return memcmp(a->hits, b->hits, sizeof(a->hits)) == 0 && memcmp(a->loud, b->loud, sizeof(a->loud)) == 0
           && a->bpm == b->bpm && a->steps == b->steps && a->from == b->from;
}

void rhythm_set_own(rhythm_t *r, size_t style, const rhythm_beat_t *beat)
{
    rhythm_beat_t toys;
    toys_beat(style, &toys);
    if (!beat || same_beat(beat, &toys)) {
        r->own_set &= (uint16_t)~(1u << style);
    } else {
        r->own[style] = *beat;
        r->own_set |= (uint16_t)(1u << style);
    }
    /* A shorter one put under the beat that plays: on at the same place in its bar. */
    if (r->on && r->style == style) r->step %= rhythm_now(r, style).steps;
}

rhythm_style_t rhythm_now(const rhythm_t *r, size_t style)
{
    rhythm_style_t s = STYLES[style];
    if (rhythm_is_own(r, style)) {
        const rhythm_beat_t *b = &r->own[style];
        s = STYLES[b->from];
        s.name = STYLES[style].name;
        s.bpm = b->bpm;
        s.steps = b->steps;
    }
    if (r->loop_bpm) s.bpm = r->loop_bpm;
    if (r->lock_bpm) s.bpm = r->lock_bpm;
    return s;
}

int rhythm_step_at(const rhythm_t *r, int64_t now_us)
{
    if (!r->on) return -1;
    rhythm_style_t s = rhythm_now(r, r->style);
    int64_t step = rhythm_step_us(&s);
    int64_t since = now_us - (r->next_us - (int64_t)r->step * step); /* from the pattern's start */
    int64_t n = since >= 0 ? since / step : -((-since + step - 1) / step);
    return (int)(((n % s.steps) + s.steps) % s.steps);
}

/* The drums in the order their hits go out: the toy's beat's own first (a closed hat sent after an
 * open one on the same step cuts it, part of how that beat sounds), then the rest. */
static void send_order(const rhythm_style_t *s, uint8_t order[RHYTHM_DRUMS])
{
    size_t n = 0;
    uint16_t in = 0;
    for (size_t l = 0; l < RHYTHM_LANES; l++) {
        size_t d = drum_of(s->lane[l].note);
        if (d == RHYTHM_DRUMS) continue;
        order[n++] = (uint8_t)d;
        in |= (uint16_t)(1u << d);
    }
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) {
        if (!(in & (1u << d))) order[n++] = (uint8_t)d;
    }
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
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) {
        if (r->sounding & (1u << d)) midi3(send, ctx, 0x80 | DRUM_CH, DRUMS[d].note, 0);
    }
    r->sounding = 0;
}

static void log_style(const char *verb, const rhythm_style_t *s, midi_send_fn send, void *ctx)
{
    char what[40];
    snprintf(what, sizeof(what), "beat %s %s (%u bpm)", verb, s->name, s->bpm);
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
        rhythm_style_t s = rhythm_now(r, style);
        log_style("start", &s, send, ctx);
    } else {
        r->loop_bpm = 0;
        send(NULL, 0, "beat stop", ctx);
    }
}

void rhythm_align(rhythm_t *r, int64_t origin_us, int64_t bar_us, int64_t from_us)
{
    if (!r->on || bar_us <= 0) return;
    rhythm_style_t s = rhythm_now(r, r->style);
    int64_t step = rhythm_step_us(&s);
    int64_t two = 2 * bar_us; /* a two-bar beat starts on an odd bar of the song */
    int64_t since = from_us - origin_us;
    int64_t pair = since >= 0 ? since / two : -((-since + two - 1) / two);
    int64_t base = origin_us + pair * two;
    int64_t n = (from_us - base + step - 1) / step;
    r->next_us = base + n * step;
    r->step = (size_t)(n % s.steps);
}

void rhythm_align_bar(rhythm_t *r, int64_t origin_us, int64_t bar_us, int64_t from_us)
{
    if (bar_us <= 0) return;
    int64_t since = from_us - origin_us;
    int64_t bars = since / bar_us + (since % bar_us > 0);
    rhythm_align(r, origin_us, bar_us, origin_us + bars * bar_us);
}

void rhythm_switch(rhythm_t *r, size_t style)
{
    if (!r->on) return;
    r->style = style;
    r->step %= rhythm_now(r, style).steps;
}

void rhythm_tick(rhythm_t *r, int64_t now_us, midi_send_fn send, void *ctx)
{
    if (!r->on || now_us < r->next_us) return;
    stop_hits(r, send, ctx);
    const rhythm_style_t s = rhythm_now(r, r->style);
    rhythm_beat_t beat;
    uint8_t order[RHYTHM_DRUMS];
    rhythm_beat(r, r->style, &beat);
    send_order(&s, order);
    uint32_t bit = 1ul << r->step;
    for (size_t i = 0; i < RHYTHM_DRUMS; i++) {
        size_t d = order[i];
        if (!(beat.hits[d] & bit)) continue;
        midi3(send, ctx, 0x90 | DRUM_CH, DRUMS[d].note, beat.loud[d] & bit ? s.accent : s.velocity);
        r->sounding |= (uint16_t)(1u << d);
    }
    r->next_us += rhythm_step_us(&s);
    r->step = (r->step + 1) % s.steps;
}
