#include <stdbool.h>
#include <string.h>

#include "fx.h"
#include "keymap.h"
#include "midi_rec.h"
#include "unity.h"

static fx_t f;
static midi_rec_t rec;

void setUp(void)
{
    fx_init(&f);
    memset(&rec, 0, sizeof(rec));
    fx_set_grid(&f, 0, 100000); /* a 16th = 100 ms */
}

void tearDown(void)
{
}

static void key(bool on, uint8_t n, int64_t t)
{
    uint8_t msg[3] = {(uint8_t)((on ? 0x90 : 0x80) | KEY_CH), n, on ? 55 : 0};
    fx_key(&f, msg, 3, t, midi_rec, &rec);
}

static void tick(int64_t from, int64_t to)
{
    for (int64_t t = from; t <= to; t += 1000) fx_tick(&f, t, midi_rec, &rec);
}

static void press(fx_kind_t k, int64_t t)
{
    fx_button(&f, k, true, t, midi_rec, &rec);
    fx_button(&f, k, false, t, midi_rec, &rec);
}

/* How many note ons for note n on channel ch are in rec. */
static int ons(uint8_t ch, uint8_t n)
{
    int c = 0;
    for (size_t i = 0; i < rec.n; i++) {
        if (rec.e[i].len == 3 && rec.e[i].msg[0] == (0x90 | ch) && rec.e[i].msg[1] == n && rec.e[i].msg[2])
            c++;
    }
    return c;
}

static int offs(uint8_t ch, uint8_t n)
{
    int c = 0;
    for (size_t i = 0; i < rec.n; i++) {
        if (rec.e[i].len == 3 && rec.e[i].msg[0] == (0x80 | ch) && rec.e[i].msg[1] == n) c++;
    }
    return c;
}

static void test_without_effects_a_key_plays_as_is(void)
{
    key(true, 60, 0);
    key(false, 60, 50000);
    TEST_ASSERT_EQUAL(2, rec.n);
    TEST_ASSERT_EQUAL(1, ons(KEY_CH, 60));
    TEST_ASSERT_EQUAL(1, offs(KEY_CH, 60));
}

static void test_octave_adds_the_note_above_and_ends_it(void)
{
    press(FX_OCTAVE, 0);
    key(true, 60, 0);
    press(FX_OCTAVE, 10); /* off while held: the copy still ends with its key */
    key(false, 60, 50000);
    TEST_ASSERT_EQUAL(1, ons(KEY_CH, 72));
    TEST_ASSERT_EQUAL(1, offs(KEY_CH, 72));
}

static void test_echo_repeats_softer_a_dotted_eighth_apart(void)
{
    press(FX_ECHO, 0);
    key(true, 60, 0);
    key(false, 60, 100000);
    tick(0, 299000);
    TEST_ASSERT_EQUAL(0, ons(FX_ECHO_CH, 60)); /* the first comes 3 16ths later */
    tick(300000, 4000000);
    TEST_ASSERT_EQUAL(fx_echo_repeats(FX_ECHO_LEVEL), ons(FX_ECHO_CH, 60));
    TEST_ASSERT_EQUAL(fx_echo_repeats(FX_ECHO_LEVEL), offs(FX_ECHO_CH, 60));
    int last = 55;
    for (size_t i = 0; i < rec.n; i++) {
        if (rec.e[i].msg[0] != (0x90 | FX_ECHO_CH)) continue;
        TEST_ASSERT_LESS_THAN(last, rec.e[i].msg[2]);
        last = rec.e[i].msg[2];
    }
}

static void test_the_echo_pot_sets_how_many_repeats_and_how_soft(void)
{
    TEST_ASSERT_EQUAL(1, fx_echo_repeats(0));
    TEST_ASSERT_EQUAL(FX_ECHO_MAX, fx_echo_repeats(127));
    TEST_ASSERT_EQUAL(40, fx_echo_decay(0));
    TEST_ASSERT_EQUAL(90, fx_echo_decay(127));
    f.echo = 127;
    press(FX_ECHO, 0);
    key(true, 60, 0);
    key(false, 60, 100000);
    tick(0, 4000000);
    TEST_ASSERT_EQUAL(FX_ECHO_MAX, ons(FX_ECHO_CH, 60));
    TEST_ASSERT_EQUAL(FX_ECHO_MAX, offs(FX_ECHO_CH, 60));
}

static void test_wide_plays_two_copies_and_off_ends_them(void)
{
    press(FX_WIDE, 0);
    key(true, 60, 0);
    TEST_ASSERT_EQUAL(1, ons(FX_WIDE_CH, 60));
    TEST_ASSERT_EQUAL(1, ons(FX_WIDE2_CH, 60));
    press(FX_WIDE, 10);
    TEST_ASSERT_EQUAL(1, offs(FX_WIDE_CH, 60));
    TEST_ASSERT_EQUAL(1, offs(FX_WIDE2_CH, 60));
    key(false, 60, 50000);
    TEST_ASSERT_EQUAL(1, offs(FX_WIDE_CH, 60)); /* not twice */
}

static void test_setup_detunes_the_wide_channels_either_way(void)
{
    fx_setup(midi_rec, &rec);
    int up = -1, down = -1;
    for (size_t i = 0; i < rec.n; i++) {
        int v = rec.e[i].msg[2] << 7 | rec.e[i].msg[1];
        if (rec.e[i].msg[0] == (0xe0 | FX_WIDE_CH)) up = v;
        if (rec.e[i].msg[0] == (0xe0 | FX_WIDE2_CH)) down = v;
    }
    TEST_ASSERT_EQUAL(8192 + FX_DETUNE, up);
    TEST_ASSERT_EQUAL(8192 - FX_DETUNE, down);
}

static void test_chord_plays_the_scale_triad(void)
{
    press(FX_CHORD, 0);
    key(true, 57, 1000); /* A: A C E */
    TEST_ASSERT_EQUAL(1, ons(KEY_CH, 57));
    TEST_ASSERT_EQUAL(1, ons(KEY_CH, 60));
    TEST_ASSERT_EQUAL(1, ons(KEY_CH, 64));
    key(false, 57, 2000);
    TEST_ASSERT_EQUAL(1, offs(KEY_CH, 60));
    TEST_ASSERT_EQUAL(1, offs(KEY_CH, 64));
    uint8_t c[2];
    fx_chord(65, c); /* F: F A C */
    TEST_ASSERT_EQUAL(69, c[0]);
    TEST_ASSERT_EQUAL(72, c[1]);
    fx_chord(71, c); /* B: B D F, the scale's own */
    TEST_ASSERT_EQUAL(74, c[0]);
    TEST_ASSERT_EQUAL(77, c[1]);
    fx_chord(61, c); /* C#, off the scale: a major triad */
    TEST_ASSERT_EQUAL(65, c[0]);
    TEST_ASSERT_EQUAL(68, c[1]);
}

/* Is note n still sounding on ch after everything in rec? One off ends it, as in the synth. */
static bool rings(uint8_t ch, uint8_t n)
{
    bool on = false;
    for (size_t i = 0; i < rec.n; i++) {
        if (rec.e[i].len != 3 || rec.e[i].msg[1] != n) continue;
        if (rec.e[i].msg[0] == (0x90 | ch)) on = true;
        if (rec.e[i].msg[0] == (0x80 | ch)) on = false;
    }
    return on;
}

/* 2026-12-22: keys 15 -> 13 with Chord, the next pressed before the first is let go. */
static void test_a_chord_keeps_the_notes_it_shares_with_the_one_before(void)
{
    press(FX_CHORD, 0);
    press(FX_WIDE, 0);
    press(FX_ECHO, 0);
    key(true, 57, 1000);   /* A C E */
    key(true, 53, 100000); /* F A C */
    key(false, 57, 150000);
    const uint8_t chans[] = {KEY_CH, FX_WIDE_CH, FX_WIDE2_CH};
    for (size_t i = 0; i < 3; i++) {
        TEST_ASSERT_TRUE(rings(chans[i], 53));
        TEST_ASSERT_TRUE(rings(chans[i], 57));
        TEST_ASSERT_TRUE(rings(chans[i], 60));
        TEST_ASSERT_FALSE(rings(chans[i], 64));
    }
    tick(151000, 460000); /* the first echoes: A's at 301-450, F's from 400 */
    TEST_ASSERT_TRUE(rings(FX_ECHO_CH, 57));
    TEST_ASSERT_FALSE(rings(FX_ECHO_CH, 64));
    key(false, 53, 500000);
    tick(501000, 6000000);
    for (uint8_t n = 53; n <= 64; n++) {
        for (size_t i = 0; i < 3; i++) TEST_ASSERT_FALSE(rings(chans[i], n));
        TEST_ASSERT_FALSE(rings(FX_ECHO_CH, n));
    }
}

static void test_wide_off_ends_the_whole_chord(void)
{
    press(FX_WIDE, 0);
    press(FX_CHORD, 0);
    key(true, 57, 1000);
    press(FX_WIDE, 2000);
    TEST_ASSERT_FALSE(rings(FX_WIDE_CH, 60));
    TEST_ASSERT_FALSE(rings(FX_WIDE2_CH, 64));
}

static void test_sub_adds_the_octave_below_the_root(void)
{
    press(FX_SUB, 0);
    press(FX_CHORD, 0);
    key(true, 57, 1000);
    TEST_ASSERT_EQUAL(1, ons(KEY_CH, 45));
    TEST_ASSERT_EQUAL(0, ons(KEY_CH, 48)); /* not under the chord's other notes */
    key(false, 57, 2000);
    TEST_ASSERT_EQUAL(1, offs(KEY_CH, 45));
}

static void test_arp_plays_the_held_keys_up_on_the_16ths(void)
{
    press(FX_ARP, 0);
    key(true, 64, 1000);
    key(true, 60, 2000);
    key(true, 67, 3000);
    TEST_ASSERT_EQUAL(0, ons(KEY_CH, 60)); /* nothing until the next 16th */
    tick(4000, 350000);                    /* 16ths at 100, 200, 300 ms */
    uint8_t played[8];
    size_t n = 0;
    for (size_t i = 0; i < rec.n && n < 8; i++) {
        if (rec.e[i].msg[0] == (0x90 | KEY_CH) && rec.e[i].msg[2]) played[n++] = rec.e[i].msg[1];
    }
    TEST_ASSERT_EQUAL(3, n);
    TEST_ASSERT_EQUAL(60, played[0]);
    TEST_ASSERT_EQUAL(64, played[1]);
    TEST_ASSERT_EQUAL(67, played[2]);
    key(false, 60, 360000);
    key(false, 64, 361000);
    key(false, 67, 362000); /* the last one let go: the arp stops */
    TEST_ASSERT_EQUAL(1, offs(KEY_CH, 67));
}

static void test_gate_chops_a_held_key_into_16ths(void)
{
    press(FX_GATE, 0);
    key(true, 60, 1000); /* sounds at once */
    tick(2000, 449000);  /* off at 50, on at 100, off at 150 ... on at 400 */
    TEST_ASSERT_EQUAL(5, ons(KEY_CH, 60));
    TEST_ASSERT_EQUAL(4, offs(KEY_CH, 60));
    key(false, 60, 450000); /* let go while sounding */
    TEST_ASSERT_EQUAL(5, offs(KEY_CH, 60));
    tick(451000, 800000);
    TEST_ASSERT_EQUAL(5, ons(KEY_CH, 60)); /* nothing more */
}

static void test_gate_off_lets_held_keys_ring(void)
{
    press(FX_GATE, 0);
    key(true, 60, 1000);
    tick(2000, 60000); /* chopped off at 50 */
    press(FX_GATE, 70000);
    TEST_ASSERT_EQUAL(2, ons(KEY_CH, 60)); /* back on at once, and stays */
    tick(71000, 500000);
    TEST_ASSERT_EQUAL(1, offs(KEY_CH, 60));
}

static void test_pump_ducks_on_the_beat_and_restores(void)
{
    f.keys = 100;
    TEST_ASSERT_EQUAL(FX_PUMP_LOW, fx_pump_level(&f, 0)); /* on the beat line */
    TEST_ASSERT_EQUAL(100, fx_pump_level(&f, 300000));    /* 3/4 of a 400 ms beat */
    TEST_ASSERT_GREATER_THAN(FX_PUMP_LOW, fx_pump_level(&f, 100000));
    TEST_ASSERT_LESS_THAN(100, fx_pump_level(&f, 100000));
    press(FX_PUMP, 0);
    tick(0, 400000);
    int low = 127, high = 0;
    for (size_t i = 0; i < rec.n; i++) {
        if (rec.e[i].msg[0] == (0xb0 | KEY_CH) && rec.e[i].msg[1] == 11) {
            if (rec.e[i].msg[2] < low) low = rec.e[i].msg[2];
            if (rec.e[i].msg[2] > high) high = rec.e[i].msg[2];
        }
    }
    TEST_ASSERT_EQUAL(FX_PUMP_LOW, low); /* 20% of 100 */
    TEST_ASSERT_EQUAL(100, high);
    TEST_ASSERT_FALSE(f.restore_keys);
    press(FX_PUMP, 410000);
    TEST_ASSERT_TRUE(f.restore_keys);
}

static void test_reset_turns_everything_off(void)
{
    press(FX_ECHO, 0);
    press(FX_ARP, 0);
    press(FX_PUMP, 0);
    fx_reset(&f, midi_rec, &rec);
    for (int k = 0; k < FX_COUNT; k++) TEST_ASSERT_FALSE(f.on[k]);
    memset(&rec, 0, sizeof(rec));
    key(true, 60, 0);
    TEST_ASSERT_EQUAL(1, rec.n); /* plain again */
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_without_effects_a_key_plays_as_is);
    RUN_TEST(test_octave_adds_the_note_above_and_ends_it);
    RUN_TEST(test_echo_repeats_softer_a_dotted_eighth_apart);
    RUN_TEST(test_the_echo_pot_sets_how_many_repeats_and_how_soft);
    RUN_TEST(test_wide_plays_two_copies_and_off_ends_them);
    RUN_TEST(test_setup_detunes_the_wide_channels_either_way);
    RUN_TEST(test_chord_plays_the_scale_triad);
    RUN_TEST(test_a_chord_keeps_the_notes_it_shares_with_the_one_before);
    RUN_TEST(test_wide_off_ends_the_whole_chord);
    RUN_TEST(test_sub_adds_the_octave_below_the_root);
    RUN_TEST(test_arp_plays_the_held_keys_up_on_the_16ths);
    RUN_TEST(test_gate_chops_a_held_key_into_16ths);
    RUN_TEST(test_gate_off_lets_held_keys_ring);
    RUN_TEST(test_pump_ducks_on_the_beat_and_restores);
    RUN_TEST(test_reset_turns_everything_off);
    return UNITY_END();
}
