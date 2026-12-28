#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "canvas.h"

/* The piano's screen, 320x240 landscape (2026-12-16; the layouts below were portrait until then):
 * what the toy is set to right now. Pure: no ESP-IDF
 * (host-tested in test/test_ui.c); screen.c feeds it and sends the frames.
 *
 *   Chicco Piano          ● PC      header: DEMO when it plays; the PC link
 *   ───────────────────────────
 *   Button  SLOW ROCK               the last style button pressed (2026-12-17)
 *   Sound                  Synth    the keys' instrument
 *   Volume   ██████░░░░    100
 *   Octave       □ □ ■ □ □
 *   Beat     Blues shuffle 88 bpm   or "off"
 *   Loop               recording
 *
 * The header also has the desk's two decks (deck.h), once one has a song: a box each, grey empty, yellow
 * loading, outlined with a song that's stopped, filled while it plays; and what a deck's button did.
 *
 * The knob turns to the Play screen: the header, then
 *
 *              Am                   what the held keys play, big
 *   ▮▯▮▯▯▮▯▮▯▮▯▯▮▯▮▯▮▯▯▮▯▮▯▯▮▯▮▯▮   all 32 keys, the pressed ones lit
 *           held back               a press kept back as a possible ghost
 *   Sound / Beat / Loop             one line each
 *
 * Every screen ends with the 8 chicks' effects, by initial, lit while on, in the
 * chicks' order (top row, then bottom row):
 *
 *   [E][C][O][A]  [P][G][S][W]      Echo Chord Octave Arp, Pump Gate Sub Wide (2026-12-17)
 *
 * The third screen, Layers (2026-11-08): the loop's layers, one row each, in the LED strip's
 * colours, with its sound and whether it plays. The knob walks through the rows before it goes
 * on to the next screen; its press mutes the row's layer or brings it back (looper_mute).
 *
 *   ▌ 1  Dubstep bass          on
 *   ▌ 2  Synth              muted       the row the knob is on: lit behind
 *   ▌ 3  Synth         mute at bar      waits for the next bar line
 *
 * The fifth screen, Check (2026-12-16, the user's ask: does every control work?): the 10 knobs laid out
 * as on the plate (rows 3-4-3, 2026-12-17), each name over its level, the boom box's VOLUME, TONE and
 * switch, the last key or button pressed and the knob's last move, and whether each I2C chip answers.
 * Whatever just changed is yellow, so a pot that moves by itself shows.
 *
 * The Beat screen (2026-12-19): the beat as a grid, a row per drum, a column per 16th; the picked drum's
 * name and row lit, a line over the step that plays. With the TAPE/RADIO switch on RADIO the keys change
 * it (beat_edit.h) and it comes up by itself. Its bottom line is the beat's name, not the chicks.
 *
 * The Debug screen: each core's load as a bar, free memory, the WiFi
 * signal, the scan loop's timing, the time since boot.
 *
 */

typedef enum {
    UI_LOOP_EMPTY,
    UI_LOOP_STOPPED, /* a loop, not playing */
    UI_LOOP_WAITING, /* RECORD pressed, waiting for the first note */
    UI_LOOP_RECORDING,
    UI_LOOP_PLAYING,
    UI_LOOP_ADDING, /* playing, a layer being recorded on top */
} ui_loop_t;

typedef enum {
    UI_SCREEN_STATUS,
    UI_SCREEN_PLAY,
    UI_SCREEN_LAYERS,
    UI_SCREEN_BEAT,
    UI_SCREEN_DEBUG,
    UI_SCREEN_SCOPE, /* Spectrum: what the PC plays, bass to highs (2026-12-17), two turns left of the first */
    UI_SCREEN_CHECK,
    UI_SCREEN_COUNT,
} ui_screen_t;

/* The Debug screen's numbers (stats.c), each over the last second. All int:
 * screen.c compares them with memcmp. */
typedef struct {
    int load[2]; /* each core's busy %, 0..100 */
    int heap_kb, heap_min_kb;
    int rssi; /* dBm; 0: no WiFi */
    int uptime_s;
    int scan_gap_ms;      /* the longest time between two scan passes (2 ms when all is well) */
    int scan_work_us;     /* a scan pass's work, on average */
    int scan_work_max_us; /* and the longest */
} ui_debug_t;

/* The Check screen's readings. Ints and char arrays only: screen.c compares it with memcmp. */
#define UI_CHECK_POTS 10
typedef struct {
    int pot[UI_CHECK_POTS];   /* 0..127, in the plate's order: beat keys filter, reverb pluck glide release,
                               tremolo drive phaser (beat tempo on RADIO) */
    int pot_hot;              /* bit per pot: changed just now */
    int box_volume, box_tone; /* 0..100; -1: not read yet */
    int box_radio;            /* 1 radio, 0 tape, -1 not read yet */
    int box_hot;              /* bit 0 volume, 1 tone, 2 switch */
    int mcp_ok, ads_ok[2];    /* the I2C chips answer: the keys' MCP23017, ADS1115 #1 (0x48), #2 (0x49) */
    int press_hot, knob_hot;
    char press[16]; /* the last key or button pressed; "": none since boot */
    char knob[8];   /* the screen knob's last move: "right", "left", "press" */
    int knob_last;  /* the screen knob moved after the last press: "Last" shows it */
} ui_check_t;

/* The Beat screen's grid. Ints and zero-filled char arrays only: screen.c compares it with memcmp. */
#define UI_BEAT_DRUMS 10
#define UI_BEAT_NOTE  24
typedef struct {
    uint32_t hits[UI_BEAT_DRUMS], loud[UI_BEAT_DRUMS]; /* bit per step of the bar shown, 0-15 */
    int step;                                          /* playing now, in the bar shown; -1: none */
    int drum;                                          /* the picked one */
    int editing;                                       /* the switch is on RADIO: the keys change it */
    int bar, bars;                                     /* shown, from 0, of */
    int own;                                           /* the user's own, not the toy's */
    int named;                                         /* name is the beat's own, from the PC's list */
    char name[16];                                     /* "Breakbeat" */
    char note[UI_BEAT_NOTE];                           /* about key 29, instead of the hint; "": none */
} ui_beat_t;

/* Where the grid sits, for the tests. */
#define UI_BEAT_X 78
#define UI_BEAT_Y 42
#define UI_BEAT_W 14 /* a step's column */
#define UI_BEAT_H 17 /* a drum's row */

/* The Spectrum screen: bars, bass to highs (main/midi_link.h MIDI_LINK_SCOPE_N), and where they stand. */
#define UI_SCOPE_N   32
#define UI_SCOPE_TOP 52
#define UI_SCOPE_H   150

#define UI_DECK_NOTE 28

/* Every field here is compared in screen.c's same() and sent by ui_wire.c: add a new one there too. */
typedef struct {
    bool pc;            /* the PC bridge answers */
    bool demo;          /* DEMO plays */
    const char *button; /* the last style button pressed, "SLOW ROCK" */
    const char *sound;  /* the keys' instrument */
    int volume;         /* 0..127 (MIDI), shown as % */
    int octave;         /* -2..2 */
    const char *beat;   /* the drum beat playing in plain words, "Breakbeat"; NULL: off */
    int beat_bpm;
    bool metro_on;     /* clicking */
    int metro_bpm;     /* its tempo, on or off (the beat's while it plays, else pot 6's); 0: none */
    int metro_flash;   /* its dot: 0 dark, 1 a click, 2 a beat 1 (metronome.h) */
    bool metro_vol_on; /* VOLUME +/- just pressed: the header shows "Metro volume N%" */
    int metro_vol;     /* the metronome's volume, 0..100 % */
    int deck[2];       /* A, B: deck_show_t (deck.h) */
    char deck_note[UI_DECK_NOTE]; /* "A: loading" in the header instead of the metronome; "": none */
    uint8_t
        fx; /* the chicks' effects on: bit per fx_kind_t (fx.h), Echo Chord Octave Arp, Pump Gate Sub Wide */
    ui_loop_t loop;
    int loop_layers; /* the one being added included */
    /* Layers screen */
    int layer_cursor;           /* the row the knob is on */
    uint8_t layer_muted;        /* bit per layer */
    uint8_t layer_pending;      /* bit per layer: muted flips at the next bar line */
    const char *layer_sound[4]; /* each layer's instrument */
    ui_screen_t screen;
    uint32_t keys;     /* the keys playing: bit 0 = key 1 */
    uint32_t held;     /* pressed but held back as a possible ghost */
    uint8_t notes[32]; /* the note each playing key sends (chord name); 0: key 1 = F, chromatic */
    ui_debug_t dbg;
    ui_check_t check;
    ui_beat_t grid;
    /* Spectrum screen, on the toy filled in only while it shows */
    uint8_t scope[UI_SCOPE_N]; /* each band's level 0..63, bass first */
    uint32_t scope_frame;      /* changes with each new picture */
    bool scope_live;           /* one came in the last second */
} ui_state_t;

/* The margin left and right. */
#define UI_LEFT 14

/* Where the volume bar sits, for the tests. */
#define UI_VOL_X 100
#define UI_VOL_W (CANVAS_W - UI_LEFT - 52 - UI_VOL_X) /* ends before a right-aligned "100%" */
#define UI_VOL_Y 108
#define UI_OCT_Y 129 /* the octave boxes' top */
#define UI_VOL_H 10

/* The key strip, for the tests. */
#define UI_KEYS    32
#define UI_STRIP_Y 96
#define UI_STRIP_H 34

/* The chicks' row, for the tests. */
#define UI_FX_Y 213
#define UI_FX_H 20
#define UI_FX_W 20
int ui_fx_x(int kind); /* the left edge of effect kind's box */

/* Colours, for the tests. */
#define UI_BG    RGB(16, 20, 40)
#define UI_GREEN RGB(95, 209, 138)
#define UI_RED   RGB(255, 90, 95)
#define UI_FX    RGB(90, 200, 255)

/* The decks' boxes in the header, for the tests: A's left edge, B is UI_DECK_W + 3 further. */
#define UI_DECK_W 20
#define UI_DECK_X (CANVAS_W - UI_LEFT - 90)
#define UI_DECK_Y 10

/* The Layers screen's rows, for the tests. */
#define UI_LAYER_ROW_Y 42
#define UI_LAYER_ROW_H 36

void ui_render(canvas_t *c, const ui_state_t *s);

/* The knob turned one step (step +1 or -1): on the Layers screen it moves through the
 * rows first (layers of them), else and past the ends to the next screen. */
void ui_knob_turn(ui_screen_t *screen, int *cursor, int step, int layers);

/* MIDI volume 0..127 as 0..100 %, rounded. */
int ui_percent(int midi);
