#include "keymap.h"

#include "demo.h"
#include "metronome.h"

#include <stdio.h>

static const char *const BUTTONS[4][N_COLS] = {
    /* AB4 */ {"SLOW ROCK", "ROCK", "NEW AGE", "DISCO", "MARCH", "WALTZ", "SAMBA", "BLUES"},
    /* AB5 */ {"TEMPO+", "TEMPO-", "VOLUME+", "VOLUME-", "RESET", "RECORD", "REPLAY", NULL},
    /* AB6 */
    {"chick 1", "chick 4", "chick 6", "chick 7", "chick 3", "chick 8", "chick 2", "chick 5"},
    /* AB7 */ {"DOG", "FROG", "RED BIRD", "BLUE BIRD", "SELECT", "DEMO", NULL, NULL},
};
/* Chicks as the user counts them (2026-11-06): two rows of four, 1-4 the top row
 * from the left, 5-8 the bottom row from the left. Chick 8 is the one next to the
 * style buttons at the BLUES end (the notes before called it T1, wrongly first). */

/* General MIDI programs for the style buttons, AB4 EF0-EF7 order. */
static const uint8_t STYLE_PROGRAM[N_COLS] = {
    81, /* SLOW ROCK: saw lead, techno beat (rhythm.c: TECHNO) */
    38, /* ROCK: growl bass, dubstep (tools/gen_growl_sf2.py takes over this program on the PC) */
    81, /* NEW AGE: saw lead, breakbeat (rhythm.c: BREAKS; MARCH's until 2026-12-17) */
    81, /* DISCO: saw lead, hard groove (rhythm.c: HARD) */
    81, /* MARCH: saw lead, industrial (rhythm.c: INDUSTRIAL) */
    81, /* WALTZ: saw lead, broken toms (rhythm.c: BROKEN; accordion and Balkan beat until 2026-12-17) */
    81, /* SAMBA: saw lead, Detroit (rhythm.c: DETROIT; marimba and samba until 2026-12-17) */
    81, /* BLUES: saw lead, minimal (rhythm.c: MINIMAL; electric piano and shuffle until 2026-12-17) */
};
/* The keys' instrument for the screen: program 0 (after RESET) or a style button's. */
const char *keymap_program_name(uint8_t program)
{
    static const char *const NAMES[N_COLS] = {
        /* Plain words (2026-12-17: "Saw lead, Am" told the user nothing) */
        "Synth", "Dubstep bass", "Synth", "Synth", "Cat", "Accordion", "Marimba", "Electric piano",
    };
    if (program == 0) return "Piano";
    for (size_t c = 0; c < N_COLS; c++) {
        if (STYLE_PROGRAM[c] == program) return NAMES[c];
    }
    return "?";
}

/* The chicks' effects by column: chick n plays fx.h's effect n-1. They played drums until 2026-11-06. */
static const uint8_t CHICK_FX[N_COLS] = {0, 3, 5, 6, 2, 7, 1, 4}; /* chicks 1 4 6 7 3 8 2 5 */

/* General MIDI drum notes for the animals, AB7 x EF0-EF7 (AB6: the chicks, no drums); 0 = none. */
static const uint8_t DRUM_NOTE[2][N_COLS] = {
    /* AB6 chicks */ {0},
    /* AB7 */ {36, 0, 48, 0, 0, 0, 0, 0}, /* dog, (frog: the metronome), red bird; blue bird: undo */
};

void keymap_init(keymap_t *k)
{
    *k = (keymap_t){.volume = DEFAULT_VOLUME, .style = DEFAULT_STYLE};
    for (size_t i = 0; i < LOOP_CHANNELS; i++) k->layer_level[i] = 127;
}

const char *keymap_button_name(size_t style)
{
    return style < N_COLS ? BUTTONS[0][style] : "?";
}

void keymap_name(size_t r, size_t c, char *buf, size_t len)
{
    if (r < 4) {
        snprintf(buf, len, "key %u", (unsigned)(r * N_COLS + c + 1));
    } else if (BUTTONS[r - 4][c]) {
        snprintf(buf, len, "%s", BUTTONS[r - 4][c]);
    } else {
        snprintf(buf, len, "?");
    }
}

static void midi3(midi_send_fn send, void *ctx, uint8_t status, uint8_t d1, uint8_t d2, const char *what)
{
    uint8_t msg[3] = {status, d1, d2};
    send(msg, 3, what, ctx);
}

static void send_volume(const keymap_t *k, midi_send_fn send, void *ctx)
{
    char what[32];
    snprintf(what, sizeof(what), "volume %d", k->volume);
    midi3(send, ctx, 0xb0 | KEY_CH, 7, (uint8_t)k->volume, what);
    midi3(send, ctx, 0xb0 | DRUM_CH, 7, (uint8_t)k->volume, what);
    midi3(send, ctx, 0xb0 | METRO_CH, 7, (uint8_t)k->volume, what); /* its own pot is CC11 under this */
    /* DEMO as loud as it was with the slider up: until 2026-12-22 it stayed at the synth's own 100. */
    midi3(send, ctx, 0xb0 | DEMO_CH, 7, (uint8_t)(k->volume * 100 / 127), what);
    for (uint8_t ch = LOOP_CH; ch < LOOP_CH + LOOP_CHANNELS; ch++) {
        uint8_t v = (uint8_t)(k->volume * k->layer_level[ch - LOOP_CH] / 127);
        midi3(send, ctx, 0xb0 | ch, 7, v, what);
        midi3(send, ctx, 0xb0 | LOOP_ECHO_CH(ch - LOOP_CH), 7, v, what);
    }
}

void keymap_set_layer_levels(keymap_t *k, const uint8_t level[LOOP_CHANNELS], midi_send_fn send, void *ctx)
{
    for (size_t i = 0; i < LOOP_CHANNELS; i++) {
        if (k->layer_level[i] == level[i]) continue;
        k->layer_level[i] = level[i];
        char what[32];
        snprintf(what, sizeof(what), "layer %u level %u", (unsigned)i + 1, level[i]);
        uint8_t v = (uint8_t)(k->volume * level[i] / 127);
        midi3(send, ctx, (uint8_t)(0xb0 | (LOOP_CH + i)), 7, v, what);
        midi3(send, ctx, (uint8_t)(0xb0 | LOOP_ECHO_CH(i)), 7, v, NULL);
    }
}

void keymap_set_volume(keymap_t *k, int volume, midi_send_fn send, void *ctx)
{
    k->volume = volume < 0 ? 0 : volume > 127 ? 127 : volume;
    send_volume(k, send, ctx);
}

static void reset(keymap_t *k, midi_send_fn send, void *ctx)
{
    midi3(send, ctx, 0xb0 | KEY_CH, 123, 0, "all notes off");
    midi3(send, ctx, 0xb0 | DRUM_CH, 123, 0, "all notes off (drums)");
    for (uint8_t ch = LOOP_CH; ch < LOOP_CH + LOOP_CHANNELS; ch++) {
        midi3(send, ctx, 0xb0 | ch, 123, 0, "all notes off (loop)");
        midi3(send, ctx, 0xb0 | LOOP_ECHO_CH(ch - LOOP_CH), 123, 0, "all notes off (loop echo)");
    }
    k->octave = 0;
    k->volume = DEFAULT_VOLUME;
    k->program = 0;
    k->style = DEFAULT_STYLE;
    k->edm = false;
    send_volume(k, send, ctx);
    uint8_t program[2] = {0xc0 | KEY_CH, 0};
    send(program, 2, "program 0", ctx);
    uint8_t kit[2] = {0xc0 | DRUM_CH, 0};
    send(kit, 2, "drum kit 0", ctx);
}

static int clamp(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

bool keymap_is_edm(size_t style)
{
    return style < N_COLS; /* every style button since 2026-12-17 */
}

uint8_t keymap_key_note(const keymap_t *k, size_t key)
{
    if (k->edm) {
        static const uint8_t MINOR[7] = {0, 2, 3, 5, 7, 8, 10};
        return (uint8_t)(SCALE_ROOT + 12 * (k->octave + (int)key / 7) + MINOR[key % 7]);
    }
    return (uint8_t)(BASE_NOTE + 12 * k->octave + (int)key);
}

uint8_t keymap_kit(size_t style)
{
    return keymap_is_edm(style) ? EDM_KIT : 0;
}

/* A style button: the keys' instrument, and the drum kit (EDM_KIT in EDM mode) unless a beat plays. */
static void style_button(keymap_t *k, size_t c, midi_send_fn send, void *ctx)
{
    char what[32];
    snprintf(what, sizeof(what), "program %u", STYLE_PROGRAM[c]);
    k->program = STYLE_PROGRAM[c];
    k->style = c;
    k->edm = keymap_is_edm(c);
    uint8_t msg[2] = {0xc0 | KEY_CH, k->program};
    send(msg, 2, what, ctx);
    if (k->beat_on) return; /* the playing beat keeps its sound */
    uint8_t kit = keymap_kit(c);
    snprintf(what, sizeof(what), "drum kit %u", kit);
    uint8_t kit_msg[2] = {0xc0 | DRUM_CH, kit};
    send(kit_msg, 2, what, ctx);
}

/* Buttons the caller handles, AB5 and AB7 x EF0-EF7. */
static const keymap_action_t ACTION[2][N_COLS] = {
    /* AB5 */ {[5] = KEYMAP_RECORD, [6] = KEYMAP_REPLAY},
    /* AB7 */ {[1] = KEYMAP_METRO, [3] = KEYMAP_UNDO, [4] = KEYMAP_SELECT, [5] = KEYMAP_DEMO},
    /* FROG was a low tom, BLUE BIRD an open hi-hat (undo since 2026-11-08: the knob's press mutes a layer) */
};

keymap_action_t keymap_event(keymap_t *k, size_t r, size_t c, bool down, midi_send_fn send, void *ctx)
{
    char what[32];
    if (r < 4) {
        size_t key = r * N_COLS + c;
        if (down) k->key_note[key] = keymap_key_note(k, key);
        snprintf(what, sizeof(what), "note %s %u", down ? "on" : "off", k->key_note[key]);
        uint8_t velocity = k->edm ? EDM_VELOCITY : VELOCITY;
        midi3(send, ctx, (down ? 0x90 : 0x80) | KEY_CH, k->key_note[key], down ? velocity : 0, what);
        return KEYMAP_NONE;
    }
    if (r == 6) {
        k->fx = CHICK_FX[c];
        k->fx_down = down;
        return KEYMAP_FX;
    }
    if (r >= 6 && DRUM_NOTE[r - 6][c]) {
        uint8_t note = DRUM_NOTE[r - 6][c];
        snprintf(what, sizeof(what), "drum %s %u", down ? "on" : "off", note);
        midi3(send, ctx, (down ? 0x90 : 0x80) | DRUM_CH, note, down ? VELOCITY : 0, what);
        return KEYMAP_NONE;
    }
    if (!down) return KEYMAP_NONE;
    if (r == 4) {
        style_button(k, c, send, ctx);
        return KEYMAP_STYLE;
    }
    if (r == 5 && c <= 1) { /* TEMPO+ / TEMPO- */
        k->octave = clamp(k->octave + (c == 0 ? 1 : -1), -MAX_OCTAVE, MAX_OCTAVE);
        snprintf(what, sizeof(what), "octave %+d (next notes)", k->octave);
        send(NULL, 0, what, ctx);
    } else if (r == 5 && c <= 3) { /* VOLUME+ / VOLUME-: the metronome's volume (main.c, mixer_click_step) */
        return c == 2 ? KEYMAP_METRO_LOUDER : KEYMAP_METRO_QUIETER;
    } else if (r == 5 && c == 4) {
        reset(k, send, ctx);
        return KEYMAP_RESET;
    } else if (r == 5 || r == 7) {
        return ACTION[r == 5 ? 0 : 1][c];
    }
    return KEYMAP_NONE;
}
