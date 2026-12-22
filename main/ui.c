#include "ui.h"

#include <stdio.h>
#include <string.h>

#include "chord.h"
#include "deck.h"

#define INK    RGB(232, 234, 246)
#define MUTED  RGB(140, 148, 190)
#define LINE   RGB(47, 53, 88)
#define ACCENT RGB(245, 197, 24)

#define LEFT  UI_LEFT
#define RIGHT (CANVAS_W - UI_LEFT)

static void dot(canvas_t *c, int cx, int cy, uint16_t color)
{
    canvas_ellipse(c, (float)cx, (float)cy, 5.0f, 5.0f, color, 0, CANVAS_H);
}

/* A deck's box: its letter, in the deck's colour once it has a song. */
static void deck_box(canvas_t *c, int d, int state)
{
    static const uint16_t COLOR[DECKS] = {UI_FX, RGB(255, 150, 60)};
    int x = UI_DECK_X + d * (UI_DECK_W + 3);
    bool lit = state == DECK_PLAYING;
    uint16_t color = state == DECK_EMPTY ? LINE : state == DECK_LOADING ? ACCENT : COLOR[d];
    canvas_fill(c, x, UI_DECK_Y, UI_DECK_W, UI_FX_H, color);
    if (!lit) canvas_fill(c, x + 2, UI_DECK_Y + 2, UI_DECK_W - 4, UI_FX_H - 4, UI_BG);
    char letter[2] = {(char)('A' + d), 0};
    int w = font_text_width(&FONT_TEXT, letter);
    canvas_text(c, &FONT_TEXT, x + (UI_DECK_W - w) / 2, UI_DECK_Y + 1, letter,
                lit                   ? UI_BG
                : state == DECK_EMPTY ? MUTED
                                      : color);
}

static void header(canvas_t *c, const ui_state_t *s)
{
    if (s->deck_note[0]) {
        canvas_text(c, &FONT_TEXT, LEFT, 10, s->deck_note, ACCENT);
    } else if (s->metro_vol_on) { /* VOLUME +/- just pressed (2026-12-17) */
        char vol[24];
        snprintf(vol, sizeof(vol), "Metro volume %d%%", s->metro_vol);
        canvas_text(c, &FONT_TEXT, LEFT, 10, vol, ACCENT);
    } else if (s->metro_on && s->metro_bpm) {
        /* The metronome, on every screen: its tempo and a dot flashing with the
         * click, red on beat 1 (the user, 2026-11-06). Takes DEMO's place. */
        char click[24];
        snprintf(click, sizeof(click), "Metronome %d bpm", s->metro_bpm);
        dot(c, LEFT + 5, 20, s->metro_flash == 2 ? UI_RED : s->metro_flash ? ACCENT : LINE);
        canvas_text(c, &FONT_TEXT, LEFT + 16, 10, click, INK);
    } else if (s->demo) {
        canvas_text(c, &FONT_TEXT, LEFT, 10, "DEMO playing", ACCENT);
    } else if (s->metro_bpm) {
        /* Off: the tempo it would click at, greyed, so the knob can be set first (the user, 2026-11-06). */
        char click[24];
        snprintf(click, sizeof(click), "Metronome %d bpm", s->metro_bpm);
        dot(c, LEFT + 5, 20, LINE);
        canvas_text(c, &FONT_TEXT, LEFT + 16, 10, click, MUTED);
    } else {
        canvas_text(c, &FONT_TEXT, LEFT, 10, "Chicco Piano", MUTED);
    }
    const char *link = s->pc ? "PC" : "no PC";
    int w = font_text_width(&FONT_TEXT, link);
    canvas_text_right(c, &FONT_TEXT, RIGHT, 10, link, s->pc ? INK : MUTED);
    if (s->deck[0] != DECK_EMPTY || s->deck[1] != DECK_EMPTY) {
        for (int d = 0; d < DECKS; d++) deck_box(c, d, s->deck[d]);
    }
    dot(c, RIGHT - w - 10, 20, s->pc ? UI_GREEN : LINE);
    canvas_fill(c, LEFT, 36, RIGHT - LEFT, 1, LINE);
}

int ui_percent(int midi)
{
    return (midi * 100 + 63) / 127; /* rounded */
}

static void volume(canvas_t *c, int v)
{
    char num[8];
    snprintf(num, sizeof(num), "%d%%", ui_percent(v));
    canvas_text(c, &FONT_TEXT, LEFT, UI_VOL_Y - 5, "Volume", MUTED);
    canvas_fill(c, UI_VOL_X, UI_VOL_Y, UI_VOL_W, UI_VOL_H, LINE);
    canvas_fill(c, UI_VOL_X, UI_VOL_Y, UI_VOL_W * v / 127, UI_VOL_H, ACCENT);
    canvas_text_right(c, &FONT_TEXT, RIGHT, UI_VOL_Y - 5, num, INK);
}

static void octave(canvas_t *c, int o)
{
    const int box = 16;
    const int gap = 6;
    const int x0 = RIGHT - 5 * box - 4 * gap;
    canvas_text(c, &FONT_TEXT, LEFT, UI_OCT_Y - 3, "Octave", MUTED);
    for (int i = 0; i < 5; i++) {
        int x = x0 + i * (box + gap);
        if (i - 2 == o) {
            canvas_fill(c, x, UI_OCT_Y, box, box, ACCENT);
        } else {
            canvas_fill(c, x, UI_OCT_Y, box, box, LINE);
            canvas_fill(c, x + 2, UI_OCT_Y + 2, box - 4, box - 4, UI_BG);
        }
    }
}

static void loop(canvas_t *c, ui_loop_t l, int layers, int y)
{
    static const char *const TEXT[] = {"empty",     "stopped", "waiting for a note",
                                       "recording", "playing", "adding"};
    char text[24];
    if (l == UI_LOOP_ADDING) {
        snprintf(text, sizeof(text), "adding layer %d", layers);
    } else if ((l == UI_LOOP_PLAYING || l == UI_LOOP_STOPPED) && layers > 1) {
        snprintf(text, sizeof(text), "%s, %d layers", TEXT[l], layers);
    } else {
        snprintf(text, sizeof(text), "%s", TEXT[l]);
    }
    canvas_text(c, &FONT_TEXT, LEFT, y, "Loop", MUTED);
    bool rec = l == UI_LOOP_RECORDING || l == UI_LOOP_ADDING;
    uint16_t color = rec ? UI_RED : l == UI_LOOP_PLAYING ? ACCENT : l == UI_LOOP_EMPTY ? MUTED : INK;
    canvas_text_right(c, &FONT_TEXT, RIGHT, y, text, color);
    if (rec) dot(c, RIGHT - font_text_width(&FONT_TEXT, text) - 10, y + 10, UI_RED);
}

static void beat_line(canvas_t *c, const ui_state_t *s, int y)
{
    canvas_text(c, &FONT_TEXT, LEFT, y, "Beat", MUTED);
    char beat[40];
    if (s->beat) {
        snprintf(beat, sizeof(beat), "%s %d bpm", s->beat, s->beat_bpm);
        canvas_text_right(c, &FONT_TEXT, RIGHT, y, beat, ACCENT);
    } else { /* the metronome is in the header */
        canvas_text_right(c, &FONT_TEXT, RIGHT, y, "off", MUTED);
    }
}

static void key_strip(canvas_t *c, const ui_state_t *s)
{
    for (int k = 0; k < UI_KEYS; k++) {
        /* Key 1 is an F: the same pitches as a piano's black keys come out short. */
        static const bool BLACK[12] = {false, true,  false, true,  false, false,
                                       true,  false, true,  false, true,  false};
        bool black = BLACK[(k + 5) % 12];
        uint32_t bit = 1ul << k;
        uint16_t color = s->keys & bit ? ACCENT : s->held & bit ? UI_RED : black ? LINE : MUTED;
        int x = LEFT + k * (RIGHT - LEFT) / UI_KEYS;
        canvas_fill(c, x, UI_STRIP_Y, 5, black ? UI_STRIP_H * 3 / 5 : UI_STRIP_H, color);
    }
}

static void play_screen(canvas_t *c, const ui_state_t *s)
{
    char name[16];
    uint8_t notes[UI_KEYS];
    size_t n = 0;
    for (int k = 0; k < UI_KEYS; k++) {
        if (s->keys & (1ul << k)) notes[n++] = s->notes[k] ? s->notes[k] : (uint8_t)(65 + k); /* 65: an F */
    }
    chord_name_notes(notes, n, name, sizeof(name));
    const font_t *font = font_text_width(&FONT_BIG, name) <= RIGHT - LEFT ? &FONT_BIG : &FONT_TITLE;
    canvas_text_center(c, font, 40, name, INK);
    key_strip(c, s);
    if (s->held) canvas_text_center(c, &FONT_TEXT, 132, "held back", UI_RED);

    canvas_text(c, &FONT_TEXT, LEFT, 152, "Sound", MUTED);
    canvas_text_right(c, &FONT_TEXT, RIGHT, 152, s->sound ? s->sound : "?", INK);
    beat_line(c, s, 171);
    loop(c, s->loop, s->loop_layers, 190);
}

static void dbg_line(canvas_t *c, int y, const char *label, const char *value, uint16_t color)
{
    canvas_text(c, &FONT_TEXT, LEFT, y, label, MUTED);
    canvas_text_right(c, &FONT_TEXT, RIGHT, y, value, color);
}

static void debug_screen(canvas_t *c, const ui_state_t *s)
{
    const ui_debug_t *d = &s->dbg;
    char v[32];
    for (int core = 0; core < 2; core++) {
        int y = 44 + core * 24;
        int load = d->load[core] < 0 ? 0 : d->load[core] > 100 ? 100 : d->load[core];
        snprintf(v, sizeof(v), "Core %d", core);
        canvas_text(c, &FONT_TEXT, LEFT, y, v, MUTED);
        canvas_fill(c, UI_VOL_X, y + 5, UI_VOL_W, UI_VOL_H, LINE);
        canvas_fill(c, UI_VOL_X, y + 5, UI_VOL_W * load / 100, UI_VOL_H, load >= 80 ? UI_RED : ACCENT);
        snprintf(v, sizeof(v), "%d%%", load);
        canvas_text_right(c, &FONT_TEXT, RIGHT, y, v, INK);
    }
    snprintf(v, sizeof(v), "%d KB", d->heap_kb);
    dbg_line(c, 94, "Free RAM", v, INK);
    snprintf(v, sizeof(v), "%d KB", d->heap_min_kb);
    dbg_line(c, 113, "Lowest", v, INK);
    if (d->rssi) {
        snprintf(v, sizeof(v), "%d dBm", d->rssi);
    } else {
        snprintf(v, sizeof(v), "off");
    }
    dbg_line(c, 132, "WiFi", v, d->rssi ? INK : MUTED);
    snprintf(v, sizeof(v), "%d ms", d->scan_gap_ms);
    dbg_line(c, 151, "Scan gap", v, d->scan_gap_ms > 20 ? UI_RED : INK);
    snprintf(v, sizeof(v), "%d.%d / %d.%d ms", d->scan_work_us / 1000, d->scan_work_us / 100 % 10,
             d->scan_work_max_us / 1000, d->scan_work_max_us / 100 % 10);
    dbg_line(c, 170, "Pass", v, INK); /* a scan pass's work: average / longest */
    snprintf(v, sizeof(v), "%d:%02d:%02d", d->uptime_s / 3600, d->uptime_s / 60 % 60, d->uptime_s % 60);
    dbg_line(c, 189, "Up", v, INK);
}

/* text centred on x. */
static void text_at(canvas_t *c, const font_t *font, int x, int y, const char *text, uint16_t color)
{
    canvas_text(c, font, x - font_text_width(font, text) / 2, y, text, color);
}

/* The Check screen's knobs as they sit on the boom box plate (2026-12-17, the user's ask): rows of
 * 3, 4, 3, the rows of 3 centred between the 4's; each knob's name with its level under it. */
static void check_knobs(canvas_t *c, const ui_check_t *k)
{
    /* The knobs' names as on the cheat sheet (2026-12-17: "click" and "metro" told the user nothing). */
    static const char *const NAME[UI_CHECK_POTS] = {"Beat",  "Keys",    "Filter",  "Reverb", "Pluck",
                                                    "Glide", "Release", "Tremolo", "Drive",  "Phaser"};
    char v[12];
    static const int ROW_START[3] = {0, 3, 7};
    static const int ROW_N[3] = {3, 4, 3};
    const int pitch = (RIGHT - LEFT) / 4;
    for (int r = 0; r < 3; r++) {
        int y = 40 + r * 36;
        int first = LEFT + pitch / 2 + (4 - ROW_N[r]) * pitch / 2; /* the first knob's centre */
        int prev_right = LEFT - 10;
        for (int j = 0; j < ROW_N[r]; j++) {
            int i = ROW_START[r] + j;
            const char *name = i == UI_CHECK_POTS - 1 && k->box_radio == 1 ? "Beat tempo" : NAME[i];
            int w = font_text_width(&FONT_TEXT, name);
            int x = first + j * pitch - w / 2;
            if (x < prev_right + 10) x = prev_right + 10; /* a long name ("Beat tempo") moves over */
            if (x + w > RIGHT) x = RIGHT - w;
            prev_right = x + w;
            int cx = x + w / 2;
            bool hot = k->pot_hot & (1 << i);
            int level = k->pot[i] < 0 ? 0 : k->pot[i] > 127 ? 127 : k->pot[i];
            text_at(c, &FONT_TEXT, cx, y, name, hot ? ACCENT : MUTED);
            snprintf(v, sizeof(v), "%d", level);
            text_at(c, &FONT_TEXT, cx, y + 17, v, hot ? ACCENT : INK);
        }
    }
}

/* The Check screen. */
static void check_screen(canvas_t *c, const ui_state_t *s)
{
    const ui_check_t *k = &s->check;
    char v[24];
    check_knobs(c, k);
    int y = 150;
    snprintf(v, sizeof(v), k->box_volume < 0 ? "VOLUME ?" : "VOLUME %d", k->box_volume);
    canvas_text(c, &FONT_TEXT, LEFT, y, v, k->box_hot & 1 ? ACCENT : INK);
    snprintf(v, sizeof(v), k->box_tone < 0 ? "TONE ?" : "TONE %d", k->box_tone);
    canvas_text(c, &FONT_TEXT, LEFT + 140, y, v, k->box_hot & 2 ? ACCENT : INK);
    canvas_text_right(c, &FONT_TEXT, RIGHT, y,
                      k->box_radio < 0 ? "?"
                      : k->box_radio   ? "RADIO"
                                       : "TAPE",
                      k->box_hot & 4 ? ACCENT : INK);
    y = 170;
    canvas_text(c, &FONT_TEXT, LEFT, y, "Last", MUTED);
    if (k->knob_last) { /* one row: whichever was touched last */
        snprintf(v, sizeof(v), "Screen knob %s", k->knob);
        canvas_text(c, &FONT_TEXT, LEFT + 50, y, v, k->knob_hot ? ACCENT : INK);
    } else {
        canvas_text(c, &FONT_TEXT, LEFT + 50, y, k->press[0] ? k->press : "-", k->press_hot ? ACCENT : INK);
    }
    y = 190; /* the I2C chips */
    canvas_text(c, &FONT_TEXT, LEFT, y, k->mcp_ok ? "MCP ok" : "MCP FAIL", k->mcp_ok ? UI_GREEN : UI_RED);
    const char *ads1 = k->ads_ok[0] ? "ADS1 ok" : "ADS1 FAIL";
    canvas_text(c, &FONT_TEXT, (CANVAS_W - font_text_width(&FONT_TEXT, ads1)) / 2, y, ads1,
                k->ads_ok[0] ? UI_GREEN : UI_RED);
    canvas_text_right(c, &FONT_TEXT, RIGHT, y, k->ads_ok[1] ? "ADS2 ok" : "ADS2 FAIL",
                      k->ads_ok[1] ? UI_GREEN : UI_RED);
}

/* A layer's state on the right: "rec", "mute at bar", "muted", "on"; returns its width. */
static int layer_state(canvas_t *c, const ui_state_t *s, int i, int y)
{
    bool muted = s->layer_muted & (1u << i);
    bool pending = s->layer_pending & (1u << i);
    bool rec = (s->loop == UI_LOOP_ADDING && i == s->loop_layers - 1) || s->loop == UI_LOOP_RECORDING;
    const char *state = "on";
    uint16_t color = UI_GREEN;
    if (rec) {
        state = "rec";
        color = UI_RED;
    } else if (pending) {
        state = muted ? "back at bar" : "mute at bar";
        color = ACCENT;
    } else if (muted) {
        state = "muted";
        color = MUTED;
    }
    canvas_text_right(c, &FONT_TEXT, RIGHT, y, state, color);
    return font_text_width(&FONT_TEXT, state);
}

/* One existing layer's row: its colour, number, sound and state. */
static void layer_row(canvas_t *c, const ui_state_t *s, int i, int y)
{
    static const uint16_t COLOR[4] = {RGB(0, 200, 220), RGB(230, 70, 220), RGB(240, 220, 40),
                                      RGB(255, 140, 30)}; /* the LED strip's cyan, magenta, yellow, orange */
    bool muted = s->layer_muted & (1u << i);
    char num[12];
    snprintf(num, sizeof(num), "%d", i + 1);
    canvas_fill(c, LEFT, y + 6, 6, UI_LAYER_ROW_H - 16, muted ? LINE : COLOR[i]);
    canvas_text(c, &FONT_TEXT, LEFT + 12, y + 7, num, muted ? MUTED : INK);
    int sw = layer_state(c, s, i, y + 7);
    /* The sound, cut to the room left of the state. */
    char sound[24];
    snprintf(sound, sizeof(sound), "%s", s->layer_sound[i] ? s->layer_sound[i] : "?");
    int room = RIGHT - sw - 8 - (LEFT + 30);
    for (size_t n = strlen(sound); n > 0 && font_text_width(&FONT_TEXT, sound) > room; n--) sound[n - 1] = 0;
    canvas_text(c, &FONT_TEXT, LEFT + 30, y + 7, sound, muted ? MUTED : INK);
}

static void layers_screen(canvas_t *c, const ui_state_t *s)
{
    if (s->loop_layers <= 0) {
        canvas_text_center(c, &FONT_TEXT, 100, "No loop", MUTED);
        canvas_text_center(c, &FONT_TEXT, 125, "RECORD starts one", MUTED);
        return;
    }
    for (int i = 0; i < 4; i++) {
        int y = UI_LAYER_ROW_Y + i * UI_LAYER_ROW_H;
        if (i >= s->loop_layers) {
            char num[12];
            snprintf(num, sizeof(num), "%d", i + 1);
            canvas_text(c, &FONT_TEXT, LEFT + 12, y + 7, num, LINE);
            continue;
        }
        if (i == s->layer_cursor) canvas_fill(c, LEFT - 6, y, RIGHT - LEFT + 12, UI_LAYER_ROW_H - 4, LINE);
        layer_row(c, s, i, y);
    }
    canvas_text_center(c, &FONT_TEXT, 189, "press: mute / unmute", MUTED);
}

void ui_knob_turn(ui_screen_t *screen, int *cursor, int step, int layers)
{
    if (*screen == UI_SCREEN_LAYERS) {
        int next = *cursor + step;
        if (next >= 0 && next < layers) {
            *cursor = next;
            return;
        }
    }
    *screen = (ui_screen_t)((*screen + step + UI_SCREEN_COUNT) % UI_SCREEN_COUNT);
    if (*screen == UI_SCREEN_LAYERS) *cursor = step > 0 || layers <= 0 ? 0 : layers - 1;
}

int ui_fx_x(int kind)
{
    /* Two groups of 4 like the chicks' two rows, a wider gap between them. */
    const int gap = 3;
    const int group_gap = 12;
    const int x0 = (CANVAS_W - (8 * UI_FX_W + 6 * gap + group_gap)) / 2;
    return x0 + kind * (UI_FX_W + gap) + (kind >= 4 ? group_gap - gap : 0);
}

/* The chicks' effects: a box per effect with its initial, lit while on. */
static void fx_row(canvas_t *c, uint8_t on)
{
    static const char LETTERS[] = "ECOAPGSW"; /* fx.h's fx_kind_t order */
    for (int k = 0; k < 8; k++) {
        int x = ui_fx_x(k);
        bool lit = on & (1u << k);
        if (lit) {
            canvas_fill(c, x, UI_FX_Y, UI_FX_W, UI_FX_H, UI_FX);
        } else {
            canvas_fill(c, x, UI_FX_Y, UI_FX_W, UI_FX_H, LINE);
            canvas_fill(c, x + 1, UI_FX_Y + 1, UI_FX_W - 2, UI_FX_H - 2, UI_BG);
        }
        char letter[2] = {LETTERS[k], 0};
        int w = font_text_width(&FONT_TEXT, letter);
        canvas_text(c, &FONT_TEXT, x + (UI_FX_W - w) / 2, UI_FX_Y + 1, letter, lit ? UI_BG : MUTED);
    }
}

/* Bars from bass (left) to highs (right): orange bass, green middle, blue highs. */
static void scope_screen(canvas_t *c, const ui_state_t *s)
{
    canvas_text(c, &FONT_TEXT, LEFT, 34, "Spectrum", MUTED);
    canvas_text_right(c, &FONT_TEXT, RIGHT, 34, "bass - highs", MUTED);
    const int bottom = UI_SCOPE_TOP + UI_SCOPE_H;
    canvas_fill(c, LEFT, bottom, RIGHT - LEFT, 1, RGB(50, 58, 96));
    if (!s->scope_live) {
        canvas_text_center(c, &FONT_TEXT, bottom - 90, "no sound from the PC", MUTED);
        return;
    }
    const int step = (RIGHT - LEFT) * 16 / UI_SCOPE_N; /* in 1/16 px */
    for (int i = 0; i < UI_SCOPE_N; i++) {
        int v = s->scope[i] > 63 ? 63 : s->scope[i];
        int h = v * UI_SCOPE_H / 63;
        if (!h) continue;
        uint16_t color = i < 8 ? RGB(255, 150, 60) : i < 20 ? UI_GREEN : UI_FX;
        canvas_fill(c, LEFT + i * step / 16, bottom - h, step / 16 - 2, h, color);
    }
}

static void beat_screen(canvas_t *c, const ui_beat_t *g)
{
    static const char *const NAME[UI_BEAT_DRUMS] = {
        "Kick", "Snare", "Clap",    "Hat",    "Open",
        "Tom",  "Tamb",  "Cowbell", "Claves", "Rumble"}; /* rhythm_drum_note's */
    for (int d = 0; d < UI_BEAT_DRUMS; d++) {
        int y = UI_BEAT_Y + d * UI_BEAT_H;
        bool picked = g->editing && d == g->drum;
        if (picked) canvas_fill(c, LEFT - 4, y, UI_BEAT_X - LEFT, UI_BEAT_H - 1, UI_FX);
        canvas_text(c, &FONT_TEXT, LEFT, y - 2, NAME[d], picked ? UI_BG : g->hits[d] ? INK : MUTED);
        for (int i = 0; i < 16; i++) {
            uint32_t bit = 1ul << i;
            uint16_t color = g->loud[d] & bit   ? ACCENT
                             : g->hits[d] & bit ? RGB(170, 134, 20)
                             : i % 4 == 0       ? RGB(62, 72, 124)
                                                : LINE;
            canvas_fill(c, UI_BEAT_X + i * UI_BEAT_W, y, UI_BEAT_W - 2, UI_BEAT_H - 2, color);
        }
    }
    if (g->step >= 0) {
        canvas_fill(c, UI_BEAT_X + g->step * UI_BEAT_W, UI_BEAT_Y - 4, UI_BEAT_W - 2, 3, INK);
        canvas_fill(c, UI_BEAT_X + g->step * UI_BEAT_W, UI_BEAT_Y + UI_BEAT_DRUMS * UI_BEAT_H - 1,
                    UI_BEAT_W - 2, 3, INK);
    }
    char line[40];
    snprintf(line, sizeof(line), "%s%s", g->own && !g->named ? "My " : "", g->name);
    canvas_text(c, &FONT_TEXT, LEFT, 214, line, g->own ? UI_GREEN : INK);
    if (g->note[0]) {
        snprintf(line, sizeof(line), "%s", g->note);
    } else if (!g->editing) {
        snprintf(line, sizeof(line), "RADIO: change it");
    } else if (g->bars > 1) {
        snprintf(line, sizeof(line), "bar %d of %d", g->bar + 1, g->bars);
    } else {
        snprintf(line, sizeof(line), "keys 1-16: steps");
    }
    canvas_text_right(c, &FONT_TEXT, RIGHT, 214, line, g->note[0] ? UI_FX : MUTED);
}

void ui_render(canvas_t *c, const ui_state_t *s)
{
    canvas_fill(c, 0, 0, CANVAS_W, CANVAS_H, UI_BG);
    header(c, s);
    if (s->screen == UI_SCREEN_BEAT) { /* ten drums: no room for the chicks' row */
        beat_screen(c, &s->grid);
        return;
    }
    fx_row(c, s->fx);
    if (s->screen == UI_SCREEN_PLAY) {
        play_screen(c, s);
        return;
    }
    if (s->screen == UI_SCREEN_LAYERS) {
        layers_screen(c, s);
        return;
    }
    if (s->screen == UI_SCREEN_DEBUG) {
        debug_screen(c, s);
        return;
    }
    if (s->screen == UI_SCREEN_CHECK) {
        check_screen(c, s);
        return;
    }
    if (s->screen == UI_SCREEN_SCOPE) {
        scope_screen(c, s);
        return;
    }

    canvas_text(c, &FONT_TEXT, LEFT, 47, "Button", MUTED);
    canvas_text(c, &FONT_TITLE, UI_VOL_X, 44, s->button ? s->button : "?", INK);
    canvas_text(c, &FONT_TEXT, LEFT, 76, "Sound", MUTED);
    canvas_text_right(c, &FONT_TEXT, RIGHT, 76, s->sound ? s->sound : "?", INK);

    volume(c, s->volume);
    octave(c, s->octave);

    beat_line(c, s, 152);
    loop(c, s->loop, s->loop_layers, 178);
}
