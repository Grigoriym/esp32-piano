#include <stdlib.h>
#include <string.h>

#include "canvas.h"
#include "deck.h"
#include "keymap.h"
#include "rhythm.h"
#include "ui_wire.h"
#include "unity.h"

static ui_state_t s;
static ui_wire_tx_t tx;
static ui_wire_rx_t rx;
static uint16_t sent_px[CANVAS_W * CANVAS_H], got_px[CANVAS_W * CANVAS_H];

/* A state with every field set to something of its own. */
void setUp(void)
{
    s = (ui_state_t){
        .pc = true,
        .button = "SLOW ROCK",
        .sound = "Synth",
        .volume = 100,
        .octave = -2,
        .beat = "Breakbeat",
        .beat_bpm = 124,
        .metro_on = true,
        .metro_bpm = 300,
        .metro_flash = 2,
        .metro_vol = 63,
        .deck = {DECK_PLAYING, DECK_LOADING},
        .fx = 0xa5,
        .loop = UI_LOOP_ADDING,
        .loop_layers = 3,
        .layer_cursor = 1,
        .layer_muted = 2,
        .layer_pending = 4,
        .layer_sound = {"Dubstep bass", "Cat", "Marimba", NULL},
        .keys = 0x80000011,
        .held = 0x100,
        .dbg = {{12, 99}, 180, 150, -61, 40000, 8, 1234, 5678},
        .check = {.pot = {0, 127, 3, 4, 5, 6, 7, 8, 9, 10},
                  .pot_hot = 0x201,
                  .box_volume = -1,
                  .box_tone = 100,
                  .box_radio = 1,
                  .box_hot = 5,
                  .mcp_ok = 1,
                  .ads_ok = {0, 1},
                  .press_hot = 1,
                  .press = "RED BIRD",
                  .knob = "left"},
        .grid = {.hits = {0x1111, 0xffff},
                 .loud = {0x8001},
                 .step = -1,
                 .drum = 9,
                 .editing = 1,
                 .bar = 1,
                 .bars = 2,
                 .own = 1,
                 .name = "Mine",
                 .note = "saved"},
        .scope_frame = 70000,
        .scope_live = true,
    };
    s.notes[0] = 33;
    s.notes[4] = 45;
    s.notes[31] = 127;
    for (int i = 0; i < UI_SCOPE_N; i++) s.scope[i] = (uint8_t)(i * 2);
    ui_wire_tx_init(&tx);
    ui_wire_rx_init(&rx);
}

void tearDown(void)
{
}

/* The bridge's part. */
static void spectrum(void)
{
    uint8_t pkt[UI_WIRE_MAX];
    size_t n = ui_wire_scope(pkt, s.scope, s.scope_frame, s.scope_live);
    TEST_ASSERT_EQUAL_INT(UI_WIRE_BAD, ui_wire_read(&rx, pkt, n - 1));
    TEST_ASSERT_NOT_EQUAL(UI_WIRE_BAD, ui_wire_read(&rx, pkt, n));
}

/* Sends what waits; returns how many packets, *draws: how many of them said "draw". */
static int pass_on(int *draws)
{
    uint8_t pkt[UI_WIRE_MAX];
    size_t n;
    int packets = 0;
    *draws = 0;
    while ((n = ui_wire_next(&tx, pkt)) > 0) {
        TEST_ASSERT_LESS_OR_EQUAL(UI_WIRE_MAX, n);
        ui_wire_result_t r = ui_wire_read(&rx, pkt, n);
        TEST_ASSERT_NOT_EQUAL(UI_WIRE_BAD, r);
        *draws += r == UI_WIRE_DRAW;
        packets++;
    }
    return packets;
}

static void same_picture(void)
{
    canvas_t a = {.px = sent_px, .h = CANVAS_H};
    canvas_t b = {.px = got_px, .h = CANVAS_H};
    ui_render(&a, &s);
    ui_render(&b, &rx.s);
    TEST_ASSERT_EQUAL_MEMORY(sent_px, got_px, sizeof(sent_px));
}

static void test_every_screen_comes_out_the_same(void)
{
    int draws;
    spectrum();
    for (int i = 0; i < UI_SCREEN_COUNT; i++) {
        s.screen = (ui_screen_t)i;
        ui_wire_put(&tx, &s, false);
        pass_on(&draws);
        TEST_ASSERT_EQUAL_INT(1, draws);
        same_picture();
    }
}

static void test_every_field_arrives(void)
{
    int draws;
    spectrum();
    s.screen = UI_SCREEN_PLAY; /* whichever page shows */
    ui_wire_put(&tx, &s, false);
    pass_on(&draws);
    TEST_ASSERT_EQUAL_INT(1, draws);
    const ui_state_t *r = &rx.s;
    TEST_ASSERT_EQUAL_MEMORY(&s.dbg, &r->dbg, sizeof(s.dbg));
    TEST_ASSERT_EQUAL_MEMORY(&s.check, &r->check, sizeof(s.check));
    TEST_ASSERT_EQUAL_MEMORY(&s.grid, &r->grid, sizeof(s.grid));
    TEST_ASSERT_EQUAL_MEMORY(s.notes, r->notes, sizeof(s.notes));
    TEST_ASSERT_EQUAL_MEMORY(s.scope, r->scope, sizeof(s.scope));
    TEST_ASSERT_EQUAL_UINT32(s.scope_frame, r->scope_frame);
    TEST_ASSERT_TRUE(r->scope_live && r->pc && r->metro_on && !r->demo && !r->metro_vol_on);
    TEST_ASSERT_EQUAL_HEX32(s.keys, r->keys);
    TEST_ASSERT_EQUAL_HEX32(s.held, r->held);
    TEST_ASSERT_EQUAL_INT(s.volume, r->volume);
    TEST_ASSERT_EQUAL_INT(s.octave, r->octave);
    TEST_ASSERT_EQUAL_INT(s.beat_bpm, r->beat_bpm);
    TEST_ASSERT_EQUAL_INT(s.metro_bpm, r->metro_bpm);
    TEST_ASSERT_EQUAL_INT(s.metro_flash, r->metro_flash);
    TEST_ASSERT_EQUAL_INT(s.metro_vol, r->metro_vol);
    TEST_ASSERT_EQUAL_INT_ARRAY(s.deck, r->deck, 2);
    TEST_ASSERT_EQUAL_HEX8(s.fx, r->fx);
    TEST_ASSERT_EQUAL_INT(s.loop, r->loop);
    TEST_ASSERT_EQUAL_INT(s.loop_layers, r->loop_layers);
    TEST_ASSERT_EQUAL_INT(s.layer_cursor, r->layer_cursor);
    TEST_ASSERT_EQUAL_HEX8(s.layer_muted, r->layer_muted);
    TEST_ASSERT_EQUAL_HEX8(s.layer_pending, r->layer_pending);
    TEST_ASSERT_EQUAL_STRING(s.button, r->button);
    TEST_ASSERT_EQUAL_STRING(s.sound, r->sound);
    TEST_ASSERT_EQUAL_STRING(s.beat, r->beat);
    for (int i = 0; i < 3; i++) TEST_ASSERT_EQUAL_STRING(s.layer_sound[i], r->layer_sound[i]);
    TEST_ASSERT_NULL(r->layer_sound[3]);
}

static void test_texts_that_go_away(void)
{
    int draws;
    strcpy(s.deck_note, "A: loading, wait for a bar!");
    ui_wire_put(&tx, &s, false);
    pass_on(&draws);
    TEST_ASSERT_EQUAL_STRING(s.deck_note, rx.s.deck_note);
    same_picture();
    s.deck_note[0] = 0;
    s.beat = NULL;
    ui_wire_put(&tx, &s, false);
    pass_on(&draws);
    TEST_ASSERT_NULL(rx.s.beat);
    same_picture();
}

static void test_only_what_changed_goes(void)
{
    int draws;
    spectrum();
    ui_wire_put(&tx, &s, false);
    pass_on(&draws);
    ui_wire_put(&tx, &s, false);
    TEST_ASSERT_EQUAL_INT(0, pass_on(&draws));
    s.keys ^= 2;
    ui_wire_put(&tx, &s, false);
    TEST_ASSERT_EQUAL_INT(1, pass_on(&draws));
    TEST_ASSERT_EQUAL_INT(1, draws);
    same_picture();
}

static void test_a_late_listener_waits_for_a_whole_set(void)
{
    int draws;
    s.screen = UI_SCREEN_BEAT;
    ui_wire_put(&tx, &s, false);
    uint8_t pkt[UI_WIRE_MAX];
    while (ui_wire_next(&tx, pkt)) { /* nobody listens yet */
    }
    s.volume = 5;
    s.grid.step = 3;
    ui_wire_put(&tx, &s, false);
    TEST_ASSERT_EQUAL_INT(2, pass_on(&draws));
    TEST_ASSERT_EQUAL_INT(0, draws);
    ui_wire_put(&tx, &s, true);
    pass_on(&draws);
    TEST_ASSERT_EQUAL_INT(0, draws); /* the Spectrum's is missing */
    spectrum();
    ui_wire_put(&tx, &s, true);
    pass_on(&draws);
    TEST_ASSERT_EQUAL_INT(1, draws);
    same_picture();
}

static void test_the_toys_names_fit(void)
{
    for (int i = 0; i < 128; i++)
        TEST_ASSERT_LESS_OR_EQUAL(UI_WIRE_TEXT, strlen(keymap_program_name((uint8_t)i)));
    for (size_t i = 0; i < 8; i++) TEST_ASSERT_LESS_OR_EQUAL(UI_WIRE_TEXT, strlen(keymap_button_name(i)));
    for (size_t i = 0; i < RHYTHM_BEATS; i++)
        TEST_ASSERT_LESS_OR_EQUAL(UI_WIRE_TEXT, strlen(rhythm_title(i)));
}

static void test_wrong_packets_change_nothing(void)
{
    int draws;
    ui_wire_put(&tx, &s, true);
    pass_on(&draws);
    ui_wire_put(&tx, &s, true);
    ui_wire_rx_t before = rx;
    uint8_t pkt[UI_WIRE_MAX + 1] = {0};
    size_t n;
    while ((n = ui_wire_next(&tx, pkt)) > 0) {
        int part = pkt[1] & ~UI_WIRE_MORE;
        pkt[0]++;
        TEST_ASSERT_EQUAL_INT(UI_WIRE_BAD, ui_wire_read(&rx, pkt, n));
        pkt[0]--;
        if (part <= UI_WIRE_DECK_NOTE) continue; /* a text may have any length */
        TEST_ASSERT_EQUAL_INT(UI_WIRE_BAD, ui_wire_read(&rx, pkt, n - 1));
        TEST_ASSERT_EQUAL_INT(UI_WIRE_BAD, ui_wire_read(&rx, pkt, n + 1));
    }
    TEST_ASSERT_EQUAL_INT(UI_WIRE_BAD, ui_wire_read(&rx, pkt, 0));
    pkt[1] = UI_WIRE_PARTS;
    TEST_ASSERT_EQUAL_INT(UI_WIRE_BAD, ui_wire_read(&rx, pkt, 20));
    TEST_ASSERT_EQUAL_MEMORY(&before, &rx, sizeof(rx));
}

/* Any bytes that get through must still draw: the sanitizers watch. */
static void test_random_packets_draw_without_harm(void)
{
    srand(1);
    int taken = 0;
    canvas_t c = {.px = got_px, .h = CANVAS_H};
    for (int i = 0; i < 20000; i++) {
        ui_wire_put(&tx, &s, true);
        uint8_t pkt[UI_WIRE_MAX];
        size_t n = 0;
        for (int skip = rand() % UI_WIRE_PARTS; skip >= 0; skip--) {
            size_t m = ui_wire_next(&tx, pkt);
            if (m) n = m;
        }
        for (size_t k = 2; k < n; k++) {
            if (rand() % 3 == 0) pkt[k] = (uint8_t)rand();
        }
        taken += ui_wire_read(&rx, pkt, n) != UI_WIRE_BAD;
        s.screen = (ui_screen_t)(rand() % UI_SCREEN_COUNT);
        if (i % 20 == 0) ui_render(&c, &rx.s);
    }
    TEST_ASSERT_GREATER_THAN(1000, taken);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_every_screen_comes_out_the_same);
    RUN_TEST(test_every_field_arrives);
    RUN_TEST(test_texts_that_go_away);
    RUN_TEST(test_only_what_changed_goes);
    RUN_TEST(test_a_late_listener_waits_for_a_whole_set);
    RUN_TEST(test_the_toys_names_fit);
    RUN_TEST(test_wrong_packets_change_nothing);
    RUN_TEST(test_random_packets_draw_without_harm);
    return UNITY_END();
}
