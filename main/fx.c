#include "fx.h"

#include <stdio.h>
#include <string.h>

#include "keymap.h"

static const uint8_t COPY_CH[] = {FX_ECHO_CH, FX_WIDE_CH, FX_WIDE2_CH};

static bool get_bit(const uint8_t *bits, uint8_t n)
{
    return bits[n >> 3] & (1u << (n & 7));
}

static void set_bit(uint8_t *bits, uint8_t n, bool on)
{
    if (on) {
        bits[n >> 3] |= (uint8_t)(1u << (n & 7));
    } else {
        bits[n >> 3] &= (uint8_t)~(1u << (n & 7));
    }
}

static int64_t floor_div(int64_t a, int64_t b)
{
    int64_t q = a / b;
    return (a % b != 0 && (a < 0) != (b < 0)) ? q - 1 : q;
}

static void midi3(midi_send_fn send, void *ctx, uint8_t status, uint8_t d1, uint8_t d2, const char *what)
{
    uint8_t msg[3] = {status, d1, d2};
    send(msg, 3, what, ctx);
}

/* Two keys can share a note: Chord on A (A C E), then F (F A C) before A is let go. The synth ends every voice of
 * a note at one note off, so letting go of A left F alone (the user, 2026-12-22: "as if something is lost"). The note
 * is counted per channel: a second on strikes it again, only the last off ends it (as take.c does for the loop). */
static void note(fx_t *f, midi_send_fn send, void *ctx, uint8_t ch, bool on, uint8_t n, uint8_t vel)
{
    int c = ch == FX_ECHO_CH ? 1 : ch == FX_WIDE_CH ? 2 : ch == FX_WIDE2_CH ? 3 : 0;
    uint8_t *count = &f->playing[c][n & 0x7f];
    if (on) {
        if (*count) midi3(send, ctx, (uint8_t)(0x80 | ch), n, 0, NULL);
        if (*count < 255) (*count)++;
        midi3(send, ctx, (uint8_t)(0x90 | ch), n, vel, NULL);
        return;
    }
    if (*count) (*count)--;
    if (*count) return; /* another key still holds it */
    midi3(send, ctx, (uint8_t)(0x80 | ch), n, 0, NULL);
}

/* value: 0 is no bend; Wide's channels add their detune. */
static void bend(midi_send_fn send, void *ctx, uint8_t ch, int value)
{
    if (ch == FX_WIDE_CH) value += FX_DETUNE;
    if (ch == FX_WIDE2_CH) value -= FX_DETUNE;
    int v = 8192 + value;
    v = v < 0 ? 0 : v > 16383 ? 16383 : v;
    midi3(send, ctx, (uint8_t)(0xe0 | ch), (uint8_t)(v & 0x7f), (uint8_t)(v >> 7), NULL);
}

void fx_init(fx_t *f)
{
    memset(f, 0, sizeof(*f));
    f->echo = FX_ECHO_LEVEL;
    f->keys = 127;
    f->pump_sent = -1;
    f->arp_note = -1;
}

int fx_echo_repeats(uint8_t level)
{
    return 1 + level * (FX_ECHO_MAX - 1) / 127;
}

int fx_echo_decay(uint8_t level)
{
    return 40 + level * 50 / 127;
}

const char *fx_name(fx_kind_t kind)
{
    static const char *const NAMES[FX_COUNT] = {"Echo", "Chord", "Octave", "Arp",
                                                "Pump", "Gate",  "Sub",    "Wide"};
    return kind < FX_COUNT ? NAMES[kind] : "?";
}

void fx_setup(midi_send_fn send, void *ctx)
{
    uint8_t chans[] = {KEY_CH,          1,
                       LOOP_CH,         LOOP_CH + 1,
                       LOOP_CH + 2,     LOOP_CH + 3,
                       LOOP_ECHO_CH(0), LOOP_ECHO_CH(1),
                       LOOP_ECHO_CH(2), LOOP_ECHO_CH(3),
                       FX_ECHO_CH,      FX_WIDE_CH,
                       FX_WIDE2_CH};
    for (size_t i = 0; i < sizeof(chans); i++) {
        uint8_t st = (uint8_t)(0xb0 | chans[i]);
        /* RPN 0 (pitch bend range) = FX_BEND_RANGE semitones, then RPN null. */
        const uint8_t msgs[6][3] = {{st, 101, 0}, {st, 100, 0},   {st, 6, FX_BEND_RANGE},
                                    {st, 38, 0},  {st, 101, 127}, {st, 100, 127}};
        for (int m = 0; m < 6; m++) send(msgs[m], 3, NULL, ctx);
        bend(send, ctx, chans[i], 0);
    }
    send(NULL, 0, "chicks: pitch bend range set", ctx);
}

void fx_set_grid(fx_t *f, int64_t origin_us, int64_t sixteenth_us)
{
    f->grid_origin_us = origin_us;
    f->sixteenth_us = sixteenth_us;
}

static int64_t step_us(const fx_t *f)
{
    return f->sixteenth_us > 0 ? f->sixteenth_us : FX_STEP_US;
}

/* Echoes waiting, kept by time; full: a note off goes out now (an echo cut short, never one stuck). */
static void queue(fx_t *f, int64_t t, uint8_t status, uint8_t n, uint8_t vel, midi_send_fn send, void *ctx)
{
    if (f->nq == FX_QUEUE) {
        if ((status & 0xf0) == 0x80) note(f, send, ctx, status & 0x0f, false, n, 0);
        return;
    }
    size_t i = f->nq++;
    while (i > 0 && f->q[i - 1].t_us > t) {
        f->q[i] = f->q[i - 1];
        i--;
    }
    f->q[i] = (fx_event_t){.t_us = t, .msg = {status, n, vel}};
}

void fx_chord(uint8_t n, uint8_t out[2])
{
    static const uint8_t MINOR[7] = {0, 2, 3, 5, 7, 8, 10}; /* A natural minor from A (pitch class 9) */
    int pc = (n + 12 - SCALE_ROOT % 12) % 12;
    int deg = -1;
    for (int i = 0; i < 7; i++) {
        if (MINOR[i] == pc) deg = i;
    }
    int up[2];
    if (deg < 0) { /* off the scale: a major triad */
        up[0] = 4;
        up[1] = 7;
    } else {
        for (int k = 0; k < 2; k++) {
            int d = deg + 2 * (k + 1);
            up[k] = MINOR[d % 7] + 12 * (d / 7) - MINOR[deg];
        }
    }
    for (int k = 0; k < 2; k++) out[k] = n + up[k] < 128 ? (uint8_t)(n + up[k]) : 0;
}

/* The notes a key's note n sounds on KEY_CH with its effects: n first, then Chord's, Octave's, Sub's. */
static int voices(uint8_t n, bool chord, bool oct, bool sub, uint8_t out[8])
{
    int k = 0;
    out[k++] = n;
    if (chord) {
        uint8_t c[2];
        fx_chord(n, c);
        for (int i = 0; i < 2; i++) {
            if (c[i]) out[k++] = c[i];
        }
    }
    for (int i = 0, base = k; oct && i < base; i++) {
        if (out[i] + 12 < 128) out[k++] = (uint8_t)(out[i] + 12);
    }
    if (sub && n >= 12) out[k++] = (uint8_t)(n - 12);
    return k;
}

/* A note from the keys (or from Arp) ends, with the copies the effects added. */
static void note_off(fx_t *f, uint8_t n, int64_t now, midi_send_fn send, void *ctx)
{
    if (!get_bit(f->sounding, n)) return;
    int64_t d = FX_ECHO_STEPS * step_us(f);
    uint8_t v[8];
    int nv = voices(n, get_bit(f->chorded, n), get_bit(f->doubled, n), get_bit(f->subbed, n), v);
    for (int i = 0; i < nv; i++) {
        note(f, send, ctx, KEY_CH, false, v[i], 0);
        if (get_bit(f->widened, n)) {
            note(f, send, ctx, FX_WIDE_CH, false, v[i], 0);
            note(f, send, ctx, FX_WIDE2_CH, false, v[i], 0);
        }
        if (get_bit(f->echoed, n)) {
            for (int k = 1; k <= fx_echo_repeats(f->echo); k++)
                queue(f, now + k * d, 0x80 | FX_ECHO_CH, v[i], 0, send, ctx);
        }
    }
    set_bit(f->sounding, n, false);
    set_bit(f->doubled, n, false);
    set_bit(f->chorded, n, false);
    set_bit(f->subbed, n, false);
    set_bit(f->widened, n, false);
    set_bit(f->echoed, n, false);
}

/* A note from the keys (or from Arp) starts, with the copies the effects add. */
static void note_on(fx_t *f, uint8_t n, uint8_t vel, int64_t now, midi_send_fn send, void *ctx)
{
    int64_t d = FX_ECHO_STEPS * step_us(f);
    note_off(f, n, now, send, ctx); /* retriggered: its copies off first */
    set_bit(f->sounding, n, true);
    set_bit(f->doubled, n, f->on[FX_OCTAVE]);
    set_bit(f->chorded, n, f->on[FX_CHORD]);
    set_bit(f->subbed, n, f->on[FX_SUB]);
    set_bit(f->widened, n, f->on[FX_WIDE]);
    set_bit(f->echoed, n, f->on[FX_ECHO]);
    uint8_t v[8];
    int nv = voices(n, f->on[FX_CHORD], f->on[FX_OCTAVE], f->on[FX_SUB], v);
    for (int i = 0; i < nv; i++) {
        note(f, send, ctx, KEY_CH, true, v[i], vel);
        if (f->on[FX_WIDE]) {
            note(f, send, ctx, FX_WIDE_CH, true, v[i], vel);
            note(f, send, ctx, FX_WIDE2_CH, true, v[i], vel);
        }
        if (!f->on[FX_ECHO]) continue;
        unsigned e = vel;
        for (int k = 1; k <= fx_echo_repeats(f->echo); k++) {
            e = e * (unsigned)fx_echo_decay(f->echo) / 100;
            queue(f, now + k * d, 0x90 | FX_ECHO_CH, v[i], (uint8_t)(e ? e : 1), send, ctx);
        }
    }
}

static void out_note(fx_t *f, bool on, uint8_t n, uint8_t vel, int64_t now, midi_send_fn send, void *ctx)
{
    if (on) {
        note_on(f, n, vel, now, send, ctx);
    } else {
        note_off(f, n, now, send, ctx);
    }
}

static bool any(const uint8_t *bits)
{
    for (int i = 0; i < 16; i++) {
        if (bits[i]) return true;
    }
    return false;
}

static void arp_stop(fx_t *f, int64_t now, midi_send_fn send, void *ctx)
{
    if (f->arp_note >= 0) out_note(f, false, (uint8_t)f->arp_note, 0, now, send, ctx);
    f->arp_note = -1;
}

/* Gate: open in the first half of each 16th of the grid. */
static bool gate_open(const fx_t *f, int64_t t)
{
    int64_t s = step_us(f);
    int64_t into = (t - f->grid_origin_us) % s;
    if (into < 0) into += s;
    return into < s / 2;
}

void fx_key(fx_t *f, const uint8_t *msg, size_t len, int64_t now_us, midi_send_fn send, void *ctx)
{
    uint8_t kind = len == 3 ? msg[0] & 0xf0 : 0;
    if ((kind != 0x90 && kind != 0x80) || (msg[0] & 0x0f) != KEY_CH) {
        send(msg, len, NULL, ctx);
        return;
    }
    uint8_t n = msg[1] & 0x7f;
    bool on = kind == 0x90 && msg[2];
    if (on) f->vel[n] = msg[2];
    set_bit(f->held, n, on);
    if (f->on[FX_ARP]) {
        if (!any(f->held)) arp_stop(f, now_us, send, ctx);
        if (!on && (int)n != f->arp_note)
            out_note(f, false, n, 0, now_us, send, ctx); /* pressed before Arp */
        return;
    }
    if (on && f->on[FX_GATE] && !gate_open(f, now_us)) return; /* it sounds when the gate opens */
    out_note(f, on, n, msg[2], now_us, send, ctx);
}

/* The next 16th line at or after t. */
static int64_t next_line(const fx_t *f, int64_t t)
{
    int64_t s = step_us(f);
    if (f->sixteenth_us <= 0) return t;
    return f->grid_origin_us + floor_div(t - f->grid_origin_us + s - 1, s) * s;
}

static void arp_step(fx_t *f, int64_t now, midi_send_fn send, void *ctx)
{
    if (!any(f->held)) {
        arp_stop(f, now, send, ctx);
        return;
    }
    int from = f->arp_note;
    int next = -1;
    for (int i = 1; i <= 128 && next < 0; i++) {
        int n = (from + i + 128) % 128;
        if (get_bit(f->held, (uint8_t)n)) next = n;
    }
    arp_stop(f, now, send, ctx);
    out_note(f, true, (uint8_t)next, f->vel[next] ? f->vel[next] : 100, now, send, ctx);
    f->arp_note = next;
}

/* Gate, on each 16th line: the held keys sound again (Arp plays its own step instead). */
static void gate_on(fx_t *f, int64_t now, midi_send_fn send, void *ctx)
{
    for (int n = 0; n < 128; n++) {
        if (get_bit(f->held, (uint8_t)n) && !get_bit(f->sounding, (uint8_t)n))
            out_note(f, true, (uint8_t)n, f->vel[n] ? f->vel[n] : 100, now, send, ctx);
    }
}

/* Gate, half a 16th later: everything sounding stops; the keys stay held. */
static void gate_off(fx_t *f, int64_t now, midi_send_fn send, void *ctx)
{
    for (int n = 0; n < 128; n++) {
        if (get_bit(f->sounding, (uint8_t)n)) out_note(f, false, (uint8_t)n, 0, now, send, ctx);
    }
}

int fx_pump_level(const fx_t *f, int64_t t)
{
    int64_t beat = 4 * step_us(f);
    int64_t into = (t - f->grid_origin_us) % beat;
    if (into < 0) into += beat;
    int64_t back = beat * FX_PUMP_BACK / 100;
    if (into >= back) return 100;
    /* Fast at first, easing in at the top: 1 - (1 - p)^2. */
    int64_t q = back - into;
    int64_t rise = 1000 - q * q * 1000 / (back * back); /* 0-1000 */
    return (int)(FX_PUMP_LOW + (100 - FX_PUMP_LOW) * rise / 1000);
}

static void pump_send(fx_t *f, int64_t now, midi_send_fn send, void *ctx)
{
    int level = f->keys * fx_pump_level(f, now) / 100;
    if (level == f->pump_sent) return;
    midi3(send, ctx, 0xb0 | KEY_CH, 11, (uint8_t)level, NULL); /* main.c copies it to the effect channels */
    f->pump_sent = level;
    f->pump_sent_us = now;
}

/* Wide's copies off now; Echo and Octave copies end with their notes. */
static void wide_off(fx_t *f, midi_send_fn send, void *ctx)
{
    for (int n = 0; n < 128; n++) {
        if (!get_bit(f->widened, (uint8_t)n)) continue;
        uint8_t k = (uint8_t)n;
        uint8_t v[8];
        int nv = voices(k, get_bit(f->chorded, k), get_bit(f->doubled, k), get_bit(f->subbed, k), v);
        for (int i = 0; i < nv; i++) {
            note(f, send, ctx, FX_WIDE_CH, false, v[i], 0);
            note(f, send, ctx, FX_WIDE2_CH, false, v[i], 0);
        }
        set_bit(f->widened, (uint8_t)n, false);
    }
}

void fx_button(fx_t *f, fx_kind_t kind, bool down, int64_t now_us, midi_send_fn send, void *ctx)
{
    if (kind >= FX_COUNT || !down) return;
    char what[32];
    f->on[kind] = !f->on[kind];
    bool on = f->on[kind];
    snprintf(what, sizeof(what), "chick: %s %s", fx_name(kind), on ? "on" : "off");
    switch (kind) {
        case FX_ARP:
            if (on) {
                f->next_step_us = next_line(f, now_us);
            } else {
                arp_stop(f, now_us, send, ctx);
                if (f->on[FX_GATE]) gate_on(f, now_us, send, ctx);
            }
            break;
        case FX_GATE:
            f->gate_was_open = true; /* closes at the next half 16th, or at once */
            if (!on && !f->on[FX_ARP]) gate_on(f, now_us, send, ctx); /* the held keys sound on */
            break;
        case FX_PUMP:
            f->pump_sent = -1;
            if (!on) f->restore_keys = true;
            break;
        case FX_WIDE:
            if (!on) wide_off(f, send, ctx);
            break;
        default: break; /* Echo, Chord, Octave, Sub: from the next note on */
    }
    send(NULL, 0, what, ctx);
}

void fx_tick(fx_t *f, int64_t now_us, midi_send_fn send, void *ctx)
{
    while (f->nq && f->q[0].t_us <= now_us) {
        const uint8_t *m = f->q[0].msg;
        note(f, send, ctx, m[0] & 0x0f, (m[0] & 0xf0) == 0x90, m[1], m[2]);
        memmove(f->q, f->q + 1, (f->nq - 1) * sizeof(f->q[0]));
        f->nq--;
    }
    if (f->on[FX_GATE]) {
        bool open = gate_open(f, now_us);
        if (!open && f->gate_was_open) gate_off(f, now_us, send, ctx);
        if (open && !f->gate_was_open && !f->on[FX_ARP]) gate_on(f, now_us, send, ctx); /* Arp steps itself */
        f->gate_was_open = open;
    }
    if (f->on[FX_ARP]) {
        int64_t s = step_us(f);
        if (f->next_step_us == 0 || now_us - f->next_step_us > s) f->next_step_us = next_line(f, now_us);
        if (now_us >= f->next_step_us) {
            arp_step(f, now_us, send, ctx);
            f->next_step_us = next_line(f, f->next_step_us + 1);
            if (f->next_step_us <= now_us) f->next_step_us = now_us + s;
        }
    } else {
        f->next_step_us = 0;
    }
    if (f->on[FX_PUMP] && (f->pump_sent < 0 || now_us - f->pump_sent_us >= FX_PUMP_US))
        pump_send(f, now_us, send, ctx);
}

void fx_reset(fx_t *f, midi_send_fn send, void *ctx)
{
    uint8_t echo = f->echo;
    uint8_t keys = f->keys;
    bool pump = f->on[FX_PUMP];
    for (size_t i = 0; i < sizeof(COPY_CH); i++) {
        midi3(send, ctx, (uint8_t)(0xb0 | COPY_CH[i]), 123, 0, NULL);
        bend(send, ctx, COPY_CH[i], 0);
    }
    bend(send, ctx, KEY_CH, 0);
    for (uint8_t ch = LOOP_CH; ch < LOOP_CH + LOOP_CHANNELS; ch++) bend(send, ctx, ch, 0);
    midi3(send, ctx, 0xb0 | KEY_CH, 64, 0, "chicks: all off"); /* Hold's pedal, from before 2026-12-17 */
    fx_init(f);
    f->echo = echo;
    f->keys = keys;
    f->restore_keys = pump;
}
