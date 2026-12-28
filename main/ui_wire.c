#include "ui_wire.h"

#include <string.h>

#include "deck.h"

#define HEADER    2
#define BIT(part) (1u << (part))
#define LAYERS    4

/* ---- Writing ---- */
typedef struct {
    uint8_t *p;
    size_t n;
} out_t;

/* bytes of v, the highest first; a negative v comes back through the signed get()s. */
static void put(out_t *o, uint32_t v, int bytes)
{
    for (int i = bytes - 1; i >= 0; i--) o->p[o->n++] = (uint8_t)(v >> (8 * i));
}

static void put_text(out_t *o, const char *text)
{
    if (!text) return;
    size_t n = strnlen(text, UI_WIRE_TEXT);
    memcpy(o->p + o->n, text, n);
    o->n += n;
}

static void put_main(out_t *o, const ui_state_t *s)
{
    put(o, s->screen, 1);
    put(o,
        (uint32_t)s->pc | (uint32_t)s->demo << 1 | (uint32_t)s->metro_on << 2
            | (uint32_t)s->metro_vol_on << 3,
        1);
    put(o, (uint32_t)s->volume, 1);
    put(o, (uint32_t)s->octave, 1);
    put(o, (uint32_t)s->beat_bpm, 2);
    put(o, (uint32_t)s->metro_bpm, 2);
    put(o, (uint32_t)s->metro_flash, 1);
    put(o, (uint32_t)s->metro_vol, 1);
    for (int d = 0; d < DECKS; d++) put(o, (uint32_t)s->deck[d], 1);
    put(o, s->fx, 1);
    put(o, s->loop, 1);
    put(o, (uint32_t)s->loop_layers, 1);
    put(o, (uint32_t)s->layer_cursor, 1);
    put(o, s->layer_muted, 1);
    put(o, s->layer_pending, 1);
}

static void put_debug(out_t *o, const ui_debug_t *d)
{
    const int v[] = {d->load[0],  d->load[1],     d->heap_kb,      d->heap_min_kb,     d->rssi,
                     d->uptime_s, d->scan_gap_ms, d->scan_work_us, d->scan_work_max_us};
    for (size_t i = 0; i < sizeof(v) / sizeof(v[0]); i++) put(o, (uint32_t)v[i], 4);
}

static void put_check(out_t *o, const ui_check_t *k)
{
    for (int i = 0; i < UI_CHECK_POTS; i++) put(o, (uint32_t)k->pot[i], 1);
    put(o, (uint32_t)k->pot_hot, 2);
    put(o, (uint32_t)k->box_volume, 1);
    put(o, (uint32_t)k->box_tone, 1);
    put(o, (uint32_t)k->box_radio, 1);
    put(o, (uint32_t)k->box_hot, 1);
    const int on[] = {k->mcp_ok, k->ads_ok[0], k->ads_ok[1], k->press_hot, k->knob_hot, k->knob_last};
    uint32_t flags = 0;
    for (size_t i = 0; i < sizeof(on) / sizeof(on[0]); i++) flags |= on[i] ? 1u << i : 0;
    put(o, flags, 1);
    memcpy(o->p + o->n, k->press, sizeof(k->press));
    o->n += sizeof(k->press);
    memcpy(o->p + o->n, k->knob, sizeof(k->knob));
    o->n += sizeof(k->knob);
}

static void put_grid(out_t *o, const ui_beat_t *g)
{
    for (int d = 0; d < UI_BEAT_DRUMS; d++) {
        put(o, g->hits[d], 2); /* the bar shown: 16 steps */
        put(o, g->loud[d], 2);
    }
    put(o, (uint32_t)g->step, 1);
    put(o, (uint32_t)g->drum, 1);
    put(o, (g->editing ? 1u : 0) | (g->own ? 2u : 0) | (g->named ? 4u : 0), 1);
    put(o, (uint32_t)g->bar, 1);
    put(o, (uint32_t)g->bars, 1);
    memcpy(o->p + o->n, g->name, sizeof(g->name));
    o->n += sizeof(g->name);
    memcpy(o->p + o->n, g->note, sizeof(g->note));
    o->n += sizeof(g->note);
}

_Static_assert(HEADER + 4 * UI_BEAT_DRUMS + 5 + sizeof(((ui_beat_t *)0)->name) + UI_BEAT_NOTE <= UI_WIRE_MAX,
               "the largest part fits");
_Static_assert(UI_DECK_NOTE - 1 <= UI_WIRE_TEXT, "a deck's note fits");

static const char *text_of(const ui_state_t *s, int part)
{
    if (part == UI_WIRE_BUTTON) return s->button;
    if (part == UI_WIRE_SOUND) return s->sound;
    if (part == UI_WIRE_BEAT) return s->beat;
    if (part == UI_WIRE_DECK_NOTE) return s->deck_note;
    return s->layer_sound[part - UI_WIRE_LAYER1];
}

/* The parts screen's picture is made of. */
static uint32_t parts_of(ui_screen_t screen)
{
    uint32_t parts = BIT(UI_WIRE_PARTS) - 1;
    if (screen != UI_SCREEN_DEBUG) parts &= ~BIT(UI_WIRE_DEBUG);
    if (screen != UI_SCREEN_CHECK) parts &= ~BIT(UI_WIRE_CHECK);
    if (screen != UI_SCREEN_BEAT) parts &= ~BIT(UI_WIRE_GRID);
    if (screen != UI_SCREEN_SCOPE) parts &= ~BIT(UI_WIRE_SCOPE);
    return parts;
}

static size_t encode(const ui_state_t *s, int part, uint8_t *pkt)
{
    out_t o = {.p = pkt};
    put(&o, UI_WIRE_VERSION, 1);
    put(&o, (uint32_t)part, 1);
    switch (part) {
        case UI_WIRE_KEYS:
            put(&o, s->keys, 4);
            put(&o, s->held, 4);
            memcpy(o.p + o.n, s->notes, sizeof(s->notes));
            o.n += sizeof(s->notes);
            break;
        case UI_WIRE_DEBUG: put_debug(&o, &s->dbg); break;
        case UI_WIRE_CHECK: put_check(&o, &s->check); break;
        case UI_WIRE_GRID: put_grid(&o, &s->grid); break;
        case UI_WIRE_SCOPE:
            put(&o, s->scope_live, 1);
            put(&o, s->scope_frame, 4);
            memcpy(o.p + o.n, s->scope, sizeof(s->scope));
            o.n += sizeof(s->scope);
            break;
        case UI_WIRE_MAIN: put_main(&o, s); break;
        default: put_text(&o, text_of(s, part)); break;
    }
    return o.n;
}

void ui_wire_tx_init(ui_wire_tx_t *t)
{
    memset(t, 0, sizeof(*t));
}

void ui_wire_put(ui_wire_tx_t *t, const ui_state_t *s, bool all)
{
    uint32_t parts = parts_of(s->screen);
    t->waiting &= parts; /* the screen turned before they went */
    for (int i = 0; i < UI_WIRE_PARTS; i++) {
        if (!(parts & BIT(i))) continue;
        uint8_t pkt[UI_WIRE_MAX];
        size_t n = encode(s, i, pkt);
        if (!all && n == t->len[i] && memcmp(pkt, t->pkt[i], n) == 0) continue;
        memcpy(t->pkt[i], pkt, n);
        t->len[i] = (uint8_t)n;
        t->waiting |= BIT(i);
    }
}

size_t ui_wire_next(ui_wire_tx_t *t, uint8_t out[UI_WIRE_MAX])
{
    for (int i = 0; i < UI_WIRE_PARTS; i++) {
        if (!(t->waiting & BIT(i))) continue;
        t->waiting &= ~BIT(i);
        memcpy(out, t->pkt[i], t->len[i]);
        if (t->waiting) out[1] |= UI_WIRE_MORE;
        return t->len[i];
    }
    return 0;
}

/* ---- Reading ---- */
typedef struct {
    const uint8_t *p;
    size_t n, len;
    bool ok; /* false: read past the end */
} in_t;

static uint32_t get(in_t *in, size_t bytes)
{
    if (in->len - in->n < bytes) {
        in->ok = false;
        return 0;
    }
    uint32_t v = 0;
    for (size_t i = 0; i < bytes; i++) v = v << 8 | in->p[in->n++];
    return v;
}

static int get_i8(in_t *in)
{
    return (int8_t)get(in, 1);
}

static void get_bytes(in_t *in, void *to, size_t n)
{
    if (in->len - in->n < n) {
        in->ok = false;
        return;
    }
    memcpy(to, in->p + in->n, n);
    in->n += n;
}

/* A text in an array of its own: always ended. */
static void get_chars(in_t *in, char *to, size_t size)
{
    get_bytes(in, to, size);
    to[size - 1] = 0;
}

static bool get_main(in_t *in, ui_state_t *s)
{
    uint32_t screen = get(in, 1);
    uint32_t flags = get(in, 1);
    s->pc = flags & 1;
    s->demo = flags & 2;
    s->metro_on = flags & 4;
    s->metro_vol_on = flags & 8;
    s->volume = get_i8(in);
    s->octave = get_i8(in);
    s->beat_bpm = (int16_t)get(in, 2);
    s->metro_bpm = (int16_t)get(in, 2);
    s->metro_flash = get_i8(in);
    s->metro_vol = get_i8(in);
    for (int d = 0; d < DECKS; d++) s->deck[d] = get_i8(in);
    s->fx = (uint8_t)get(in, 1);
    uint32_t loop = get(in, 1);
    s->loop_layers = get_i8(in);
    s->layer_cursor = get_i8(in);
    s->layer_muted = (uint8_t)get(in, 1);
    s->layer_pending = (uint8_t)get(in, 1);
    /* What ui_render looks up in tables. */
    if (screen >= UI_SCREEN_COUNT || loop > UI_LOOP_ADDING || s->volume < 0) return false;
    s->screen = (ui_screen_t)screen;
    s->loop = (ui_loop_t)loop;
    return true;
}

static void get_debug(in_t *in, ui_debug_t *d)
{
    int *const v[] = {&d->load[0],  &d->load[1],     &d->heap_kb,      &d->heap_min_kb,     &d->rssi,
                      &d->uptime_s, &d->scan_gap_ms, &d->scan_work_us, &d->scan_work_max_us};
    for (size_t i = 0; i < sizeof(v) / sizeof(v[0]); i++) *v[i] = (int32_t)get(in, 4);
}

static void get_check(in_t *in, ui_check_t *k)
{
    for (int i = 0; i < UI_CHECK_POTS; i++) k->pot[i] = get_i8(in);
    k->pot_hot = (int)get(in, 2);
    k->box_volume = get_i8(in);
    k->box_tone = get_i8(in);
    k->box_radio = get_i8(in);
    k->box_hot = get_i8(in);
    uint32_t flags = get(in, 1);
    int *const on[] = {&k->mcp_ok, &k->ads_ok[0], &k->ads_ok[1], &k->press_hot, &k->knob_hot, &k->knob_last};
    for (size_t i = 0; i < sizeof(on) / sizeof(on[0]); i++) *on[i] = (int)(flags >> i & 1);
    get_chars(in, k->press, sizeof(k->press));
    get_chars(in, k->knob, sizeof(k->knob));
}

static bool get_grid(in_t *in, ui_beat_t *g)
{
    for (int d = 0; d < UI_BEAT_DRUMS; d++) {
        g->hits[d] = get(in, 2);
        g->loud[d] = get(in, 2);
    }
    g->step = get_i8(in);
    g->drum = get_i8(in);
    uint32_t flags = get(in, 1);
    g->editing = (int)(flags & 1);
    g->own = (int)(flags >> 1 & 1);
    g->named = (int)(flags >> 2 & 1);
    g->bar = get_i8(in);
    g->bars = get_i8(in);
    get_chars(in, g->name, sizeof(g->name));
    get_chars(in, g->note, sizeof(g->note));
    return g->step < 16;
}

/* A name: into its place in text, and the state's pointer to it. No bytes: NULL. */
static bool get_text(in_t *in, ui_wire_rx_t *r, int part)
{
    size_t n = in->len - in->n;
    if (n > UI_WIRE_TEXT) return false;
    if (part == UI_WIRE_DECK_NOTE) {
        if (n >= sizeof(r->s.deck_note)) return false;
        memset(r->s.deck_note, 0, sizeof(r->s.deck_note));
        get_bytes(in, r->s.deck_note, n);
        return true;
    }
    char *text = r->text[part]; /* the names are parts 0..6 */
    get_bytes(in, text, n);
    text[n] = 0;
    const char *name = n ? text : NULL;
    if (part == UI_WIRE_BUTTON) {
        r->s.button = name;
    } else if (part == UI_WIRE_SOUND) {
        r->s.sound = name;
    } else if (part == UI_WIRE_BEAT) {
        r->s.beat = name;
    } else {
        r->s.layer_sound[part - UI_WIRE_LAYER1] = name;
    }
    return true;
}

_Static_assert(UI_WIRE_LAYER4 + 1 == sizeof(((ui_wire_rx_t *)0)->text) / (UI_WIRE_TEXT + 1),
               "a place per name");
_Static_assert(UI_WIRE_LAYER4 - UI_WIRE_LAYER1 + 1 == LAYERS, "a name per layer");

void ui_wire_rx_init(ui_wire_rx_t *r)
{
    memset(r, 0, sizeof(*r));
}

ui_wire_result_t ui_wire_read(ui_wire_rx_t *r, const uint8_t *pkt, size_t len)
{
    if (len < HEADER || len > UI_WIRE_MAX || pkt[0] != UI_WIRE_VERSION) return UI_WIRE_BAD;
    const int part = pkt[1] & ~UI_WIRE_MORE;
    if (part >= UI_WIRE_PARTS) return UI_WIRE_BAD;
    in_t in = {.p = pkt, .n = HEADER, .len = len, .ok = true};
    ui_state_t s = r->s; /* kept only when the whole packet makes sense */
    bool good = true;
    switch (part) {
        case UI_WIRE_KEYS:
            s.keys = get(&in, 4);
            s.held = get(&in, 4);
            get_bytes(&in, s.notes, sizeof(s.notes));
            break;
        case UI_WIRE_DEBUG: get_debug(&in, &s.dbg); break;
        case UI_WIRE_CHECK: get_check(&in, &s.check); break;
        case UI_WIRE_GRID: good = get_grid(&in, &s.grid); break;
        case UI_WIRE_SCOPE:
            s.scope_live = get(&in, 1);
            s.scope_frame = get(&in, 4);
            get_bytes(&in, s.scope, sizeof(s.scope));
            break;
        case UI_WIRE_MAIN: good = get_main(&in, &s); break;
        default:
            if (!get_text(&in, r, part)) return UI_WIRE_BAD;
            s = r->s;
            break;
    }
    if (!good || !in.ok || in.n != len) return UI_WIRE_BAD;
    r->s = s;
    r->seen |= BIT(part);
    uint32_t need = parts_of(r->s.screen);
    if (pkt[1] & UI_WIRE_MORE || (r->seen & need) != need) return UI_WIRE_WAIT;
    return UI_WIRE_DRAW;
}
