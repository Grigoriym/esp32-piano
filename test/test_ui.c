#include <string.h>

#include <stdio.h>
#include <stdlib.h>

#include "deck.h"
#include "ui.h"
#include "unity.h"

static uint16_t px[CANVAS_W * CANVAS_H];
static canvas_t c = {.px = px, .y0 = 0, .h = CANVAS_H};
static ui_state_t s;

void setUp(void)
{
    s = (ui_state_t){.pc = true, .sound = "Piano", .volume = 100, .loop = UI_LOOP_EMPTY};
}

void tearDown(void)
{
}

static int count(uint16_t color)
{
    int n = 0;
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++) n += px[i] == color;
    return n;
}

static void test_volume_bar_follows_the_volume(void)
{
    const int mid = UI_VOL_Y + UI_VOL_H / 2;
    s.volume = 127;
    ui_render(&c, &s);
    TEST_ASSERT_NOT_EQUAL(canvas_get(&c, UI_VOL_X + 1, mid), canvas_get(&c, UI_VOL_X + UI_VOL_W + 2, mid));
    uint16_t full = canvas_get(&c, UI_VOL_X + 1, mid);
    TEST_ASSERT_EQUAL_HEX16(full, canvas_get(&c, UI_VOL_X + UI_VOL_W - 1, mid));

    s.volume = 0;
    ui_render(&c, &s);
    TEST_ASSERT_NOT_EQUAL(full, canvas_get(&c, UI_VOL_X + 1, mid));

    s.volume = 64;
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(full, canvas_get(&c, UI_VOL_X + UI_VOL_W / 2 - 2, mid));
    TEST_ASSERT_NOT_EQUAL(full, canvas_get(&c, UI_VOL_X + UI_VOL_W / 2 + 2, mid));
}

static void test_percent_from_midi_volume(void)
{
    TEST_ASSERT_EQUAL_INT(0, ui_percent(0));
    TEST_ASSERT_EQUAL_INT(79, ui_percent(100));
    TEST_ASSERT_EQUAL_INT(50, ui_percent(64));
    TEST_ASSERT_EQUAL_INT(100, ui_percent(127));
}

static void test_green_dot_only_while_the_pc_answers(void)
{
    ui_render(&c, &s);
    TEST_ASSERT_TRUE(count(UI_GREEN) > 20);
    s.pc = false;
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL(0, count(UI_GREEN));
}

static void test_red_only_while_recording(void)
{
    s.loop = UI_LOOP_PLAYING;
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL(0, count(UI_RED));
    s.loop = UI_LOOP_RECORDING;
    ui_render(&c, &s);
    TEST_ASSERT_TRUE(count(UI_RED) > 20);
}

static void test_every_state_draws_inside_the_screen(void)
{
    /* ASan catches a write off the canvas; long names and the extremes. */
    const char *sounds[] = {"Distortion guitar", "Electric piano", NULL};
    for (int i = 0; i < 3; i++) {
        for (int o = -2; o <= 2; o++) {
            for (int l = UI_LOOP_EMPTY; l <= UI_LOOP_ADDING; l++) {
                s = (ui_state_t){.pc = o & 1,
                                 .demo = l & 1,
                                 .sound = sounds[i],
                                 .volume = 127 * (l & 1),
                                 .octave = o,
                                 .beat = i ? "SLOW ROCK" : NULL,
                                 .beat_bpm = 116,
                                 .metro_on = o > 0,
                                 .metro_bpm = o ? 180 : 0, /* the header's click, on and off, with DEMO too */
                                 .metro_flash = o > 1 ? 2 : o,
                                 .loop = (ui_loop_t)l};
                ui_render(&c, &s);
            }
        }
    }
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, CANVAS_W / 2, CANVAS_H - 2));
}

static void test_play_screen_lights_the_pressed_keys(void)
{
    const int y = UI_STRIP_Y + UI_STRIP_H - 2;
    const int x1 = UI_LEFT + 2;                                     /* key 1 */
    const int x2 = UI_LEFT + 7 * (CANVAS_W - 2 * UI_LEFT) / 32 + 2; /* key 8, a white key too */
    s.screen = UI_SCREEN_PLAY;
    ui_render(&c, &s);
    uint16_t idle = canvas_get(&c, x1, y);
    TEST_ASSERT_EQUAL_HEX16(idle, canvas_get(&c, x2, y));

    s.keys = 1ul << 0;
    ui_render(&c, &s);
    TEST_ASSERT_NOT_EQUAL(idle, canvas_get(&c, x1, y));
    TEST_ASSERT_EQUAL_HEX16(idle, canvas_get(&c, x2, y));

    s.keys = 0;
    s.held = 1ul << 7;
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(UI_RED, canvas_get(&c, x2, y));
}

static void test_play_screen_draws_inside_the_screen(void)
{
    s.screen = UI_SCREEN_PLAY;
    s.sound = "Distortion guitar";
    s.beat = "SLOW ROCK";
    s.beat_bpm = 116;
    s.keys = 0xfffffffful;
    s.held = 0xfffffffful;
    ui_render(&c, &s);
    /* every chord's longest name fits: A# (the widest root) with the longest suffix */
    s.keys = 1ul << 5 | 1ul << 8 | 1ul << 11 | 1ul << 15; /* A#m7b5 */
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, CANVAS_W / 2, CANVAS_H - 2));
}

static void test_chicks_light_on_every_screen(void)
{
    for (int scr = 0; scr < UI_SCREEN_COUNT; scr++) {
        if (scr == UI_SCREEN_BEAT) continue; /* ten drums: no room for them */
        s.screen = (ui_screen_t)scr;
        s.fx = 0;
        ui_render(&c, &s);
        for (int k = 0; k < 8; k++)
            TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, ui_fx_x(k) + 2, UI_FX_Y + 2));
        s.fx = (1u << 1) | (1u << 6); /* Chord, Sub */
        ui_render(&c, &s);
        for (int k = 0; k < 8; k++) {
            uint16_t want = k == 1 || k == 6 ? UI_FX : UI_BG;
            TEST_ASSERT_EQUAL_HEX16(want, canvas_get(&c, ui_fx_x(k) + 2, UI_FX_Y + 2));
        }
    }
    TEST_ASSERT_TRUE(ui_fx_x(0) >= UI_LEFT && ui_fx_x(7) + UI_FX_W <= CANVAS_W - UI_LEFT);
}

static void test_debug_screen_draws_inside_the_screen(void)
{
    /* ASan catches a write off the canvas; the extremes and past them. */
    s.screen = UI_SCREEN_DEBUG;
    s.dbg = (ui_debug_t){.load = {150, -5},
                         .heap_kb = 999999,
                         .heap_min_kb = 999999,
                         .rssi = -100,
                         .uptime_s = 999999,
                         .scan_gap_ms = 99999,
                         .scan_work_us = 99999,
                         .scan_work_max_us = 999999};
    ui_render(&c, &s);
    s.dbg = (ui_debug_t){0};
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, CANVAS_W / 2, CANVAS_H - 2));
}

static void test_layers_screen_draws_inside_the_screen(void)
{
    s.screen = UI_SCREEN_LAYERS;
    ui_render(&c, &s); /* no loop */
    s.loop = UI_LOOP_ADDING;
    s.loop_layers = 4;
    s.layer_cursor = 3;
    s.layer_muted = 0x05;
    s.layer_pending = 0x02;
    s.layer_sound[0] = "A very long sound name that does not fit";
    ui_render(&c, &s);
    TEST_ASSERT_TRUE(count(UI_RED) > 5); /* layer 4 recording */
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, CANVAS_W / 2, CANVAS_H - 2));
}

static void test_layers_screen_shows_which_layer_plays(void)
{
    s.screen = UI_SCREEN_LAYERS;
    s.loop = UI_LOOP_PLAYING;
    s.loop_layers = 2;
    ui_render(&c, &s);
    int on = count(UI_GREEN);
    s.layer_muted = 0x02;
    ui_render(&c, &s);
    TEST_ASSERT_TRUE(count(UI_GREEN) < on); /* one "on" fewer */
}

static void test_the_knob_walks_the_layers_before_the_next_screen(void)
{
    ui_screen_t screen = UI_SCREEN_PLAY;
    int cursor = 2;
    ui_knob_turn(&screen, &cursor, 1, 3);
    TEST_ASSERT_EQUAL(UI_SCREEN_LAYERS, screen);
    TEST_ASSERT_EQUAL(0, cursor);
    ui_knob_turn(&screen, &cursor, 1, 3);
    ui_knob_turn(&screen, &cursor, 1, 3);
    TEST_ASSERT_EQUAL(UI_SCREEN_LAYERS, screen);
    TEST_ASSERT_EQUAL(2, cursor);
    ui_knob_turn(&screen, &cursor, 1, 3);
    TEST_ASSERT_EQUAL(UI_SCREEN_BEAT, screen);
    ui_knob_turn(&screen, &cursor, -1, 3); /* back in from the end: the last layer */
    TEST_ASSERT_EQUAL(UI_SCREEN_LAYERS, screen);
    TEST_ASSERT_EQUAL(2, cursor);
    ui_knob_turn(&screen, &cursor, -1, 0); /* no loop: one stop */
    TEST_ASSERT_EQUAL(UI_SCREEN_PLAY, screen);
    ui_knob_turn(&screen, &cursor, 1, 0);
    TEST_ASSERT_EQUAL(UI_SCREEN_LAYERS, screen);
    TEST_ASSERT_EQUAL(0, cursor);
    ui_knob_turn(&screen, &cursor, -1, 0);
    TEST_ASSERT_EQUAL(UI_SCREEN_PLAY, screen);
    screen = UI_SCREEN_CHECK;
    ui_knob_turn(&screen, &cursor, 1, 0);
    TEST_ASSERT_EQUAL(UI_SCREEN_STATUS, screen);
    ui_knob_turn(&screen, &cursor, -1, 0); /* one turn back from the first screen: Check */
    TEST_ASSERT_EQUAL(UI_SCREEN_CHECK, screen);
}

static void test_check_screen_draws_inside_the_screen(void)
{
    s.screen = UI_SCREEN_CHECK;
    for (int i = 0; i < UI_CHECK_POTS; i++) s.check.pot[i] = i * 14;
    s.check.pot[0] = 999; /* clamped */
    s.check.pot_hot = 0x3FF;
    s.check.box_volume = -1;
    s.check.box_tone = 100;
    s.check.box_radio = 1;
    s.check.box_hot = 7;
    s.check.mcp_ok = 0; /* FAIL is the widest */
    snprintf(s.check.press, sizeof(s.check.press), "%s", "VOLUME +");
    snprintf(s.check.knob, sizeof(s.check.knob), "%s", "press");
    ui_render(&c, &s);
    TEST_ASSERT_TRUE(count(UI_RED) > 20);
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, CANVAS_W / 2, CANVAS_H - 2));
}

static void test_the_spectrum_draws_bars_or_says_why_not(void)
{
    s.screen = UI_SCREEN_SCOPE;
    const int bottom = UI_SCOPE_TOP + UI_SCOPE_H;
    const int mid_band_x = UI_LEFT + 12 * (CANVAS_W - 2 * UI_LEFT) / UI_SCOPE_N + 2; /* band 12: green */
    ui_render(&c, &s);
    TEST_ASSERT_NOT_EQUAL(UI_GREEN, px[(bottom - 5) * CANVAS_W + mid_band_x]); /* no picture from the PC */
    s.scope_live = true;
    s.scope[12] = 63; /* full */
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(UI_GREEN, px[(bottom - 5) * CANVAS_W + mid_band_x]);
    TEST_ASSERT_EQUAL_HEX16(UI_GREEN, px[UI_SCOPE_TOP * CANVAS_W + mid_band_x]);
    TEST_ASSERT_NOT_EQUAL(UI_GREEN, px[(bottom - 5) * CANVAS_W + mid_band_x + 30]); /* band 15: silent */
}

static void test_beat_screen_shows_the_hits_inside_the_screen(void)
{
    s.screen = UI_SCREEN_BEAT;
    s.grid = (ui_beat_t){.step = -1, .bars = 1, .name = "Breakbeat", .editing = 1, .own = 1};
    const int y = UI_BEAT_Y + (UI_BEAT_DRUMS - 1) * UI_BEAT_H + 4; /* the last drum, its last step */
    const int x = UI_BEAT_X + 15 * UI_BEAT_W + 4;
    ui_render(&c, &s);
    uint16_t off = canvas_get(&c, x, y);
    s.grid.hits[UI_BEAT_DRUMS - 1] = s.grid.loud[UI_BEAT_DRUMS - 1] = 1u << 15;
    ui_render(&c, &s);
    TEST_ASSERT_NOT_EQUAL(off, canvas_get(&c, x, y));
    TEST_ASSERT_EQUAL_HEX16(off, canvas_get(&c, x - UI_BEAT_W, y));
    TEST_ASSERT_TRUE(UI_BEAT_X + 16 * UI_BEAT_W <= CANVAS_W);
    /* Key 29's answer, at its longest, beside the longest name. */
    s.grid.named = 1;
    memset(s.grid.name, 'W', sizeof(s.grid.name) - 1);
    memset(s.grid.note, 'm', sizeof(s.grid.note) - 1);
    ui_render(&c, &s);
    for (int i = 0; i < CANVAS_H; i++) TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, CANVAS_W - 1, i));
}

static void test_deck_boxes(void)
{
    const int x = UI_DECK_X + 2; /* just inside the outline */
    const int y = UI_DECK_Y + 2;
    s.metro_on = true;
    s.metro_bpm = 130;
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, UI_DECK_X, y)); /* no songs: no boxes */
    s.deck[0] = DECK_PLAYING;
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(UI_FX, canvas_get(&c, x, y));
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, x + UI_DECK_W + 3, y));
    s.deck[0] = DECK_STOPPED;
    ui_render(&c, &s);
    TEST_ASSERT_EQUAL_HEX16(UI_FX, canvas_get(&c, UI_DECK_X, y));
    TEST_ASSERT_EQUAL_HEX16(UI_BG, canvas_get(&c, x, y));
    const char *ppm = getenv("UI_DECK_PPM"); /* to look at it */
    if (!ppm) return;
    s.deck[0] = DECK_PLAYING;
    s.deck[1] = DECK_LOADING;
    ui_render(&c, &s);
    FILE *f = fopen(ppm, "wb");
    fprintf(f, "P6 %d 120 255\n", CANVAS_W);
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < CANVAS_W * 60; i++) {
            uint16_t p = px[i];
            fputc((p >> 11) << 3, f);
            fputc((p >> 5 & 63) << 2, f);
            fputc((p & 31) << 3, f);
        }
        strcpy(s.deck_note, "A: close the layer first");
        ui_render(&c, &s);
    }
    fclose(f);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_spectrum_draws_bars_or_says_why_not);
    RUN_TEST(test_beat_screen_shows_the_hits_inside_the_screen);
    RUN_TEST(test_check_screen_draws_inside_the_screen);
    RUN_TEST(test_debug_screen_draws_inside_the_screen);
    RUN_TEST(test_layers_screen_draws_inside_the_screen);
    RUN_TEST(test_layers_screen_shows_which_layer_plays);
    RUN_TEST(test_the_knob_walks_the_layers_before_the_next_screen);
    RUN_TEST(test_chicks_light_on_every_screen);
    RUN_TEST(test_volume_bar_follows_the_volume);
    RUN_TEST(test_percent_from_midi_volume);
    RUN_TEST(test_green_dot_only_while_the_pc_answers);
    RUN_TEST(test_red_only_while_recording);
    RUN_TEST(test_every_state_draws_inside_the_screen);
    RUN_TEST(test_play_screen_lights_the_pressed_keys);
    RUN_TEST(test_play_screen_draws_inside_the_screen);
    RUN_TEST(test_deck_boxes);
    return UNITY_END();
}
