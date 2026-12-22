/* The deck player against the toy's own looper and beat: what a deck plays must be what the loop's last
 * pass was, round after round. */
#include "deck_player.h"

#include <stdlib.h>
#include <string.h>

#include "looper.h"
#include "mixer.h"
#include "rhythm.h"
#include "unity.h"

#define LEAD 150000
#define SCAN 7000

typedef struct {
    int64_t at;
    int deck;
    uint8_t msg[3];
    int len;
} got_t;

static got_t got[200000];
static int n_got;
static int64_t clock_us; /* when what comes out was sent */

static void out(void *ctx, int deck, const uint8_t *msg, int len)
{
    (void)ctx;
    got_t *g = &got[n_got++];
    *g = (got_t){.at = clock_us, .deck = deck, .len = len};
    memcpy(g->msg, msg, (size_t)len);
}

void setUp(void)
{
    deck_player_init();
    n_got = 0;
}

void tearDown(void)
{
}

static void run(int64_t until)
{
    for (int64_t next; (next = deck_player_next()) <= until;) {
        clock_us = next;
        deck_player_run(next, out, NULL);
    }
}

static void heard3(int64_t at, uint8_t a, uint8_t b, uint8_t c)
{
    uint8_t m[3] = {a, b, c};
    deck_player_heard(at, m, 3);
}

static void order(char what, int deck, int64_t at, uint32_t len, uint32_t bar)
{
    deck_line_t d = {.what = what, .deck = deck, .len_us = len, .bar_us = bar};
    deck_player_order(&d, at);
}

/* The first note on of a pitch at or after a time. */
static const got_t *note_after(int64_t t, uint8_t status, uint8_t note)
{
    for (int i = 0; i < n_got; i++) {
        if (got[i].at >= t && got[i].msg[0] == status && got[i].msg[1] == note) return &got[i];
    }
    return NULL;
}

/* ---- the toy, as main.c runs it ---- */
static looper_t loop;
static rhythm_t beat;
static int64_t toy_now;
static got_t sent[20000]; /* the notes it sent the synth */
static int n_sent;

static void toy_send(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    (void)what;
    if (!len) return;
    int64_t at = *(const int64_t *)ctx;
    toy_now += 13;                                                 /* time goes on between two messages */
    int64_t delay = at > toy_now ? (at - toy_now) / 100 * 100 : 0; /* as midi_link_send_at rounds it */
    deck_player_heard(toy_now + delay, msg, (int)len);
    got_t *g = &sent[n_sent++];
    *g = (got_t){.at = at, .len = (int)len};
    memcpy(g->msg, msg, len);
}

static void toy_until(int64_t t)
{
    while (toy_now < t) {
        int64_t ahead = toy_now + LEAD;
        const rhythm_style_t s = rhythm_now(&beat, beat.style);
        int64_t step = rhythm_step_us(&s);
        looper_set_grid(&loop, beat.next_us - (int64_t)beat.step * step, 16 * step);
        looper_tick(&loop, ahead, toy_send, &loop.due_us);
        int64_t due = beat.next_us;
        rhythm_tick(&beat, ahead, toy_send, &due);
        toy_now += SCAN - toy_now % 100;
    }
}

static bool note_on(const uint8_t *m)
{
    return (m[0] & 0xf0) == 0x90 && m[2];
}

static void test_a_deck_plays_what_the_loop_played(void)
{
    looper_init(&loop);
    memset(&beat, 0, sizeof(beat));
    toy_now = 1000000;
    n_sent = 0;
    int64_t t0 = toy_now;
    rhythm_toggle(&beat, 0, toy_now, toy_send, &toy_now);
    rhythm_style_t s = rhythm_now(&beat, 0);
    int64_t bar = 16 * rhythm_step_us(&s);
    looper_record(&loop, toy_now, toy_send, &toy_now);
    /* One bar: a bass, and a pad from its middle held over the end. */
    static const struct {
        int64_t at;
        uint8_t msg[3];
    } KEYS[] = {{0, {0x90, 40, 55}},       {200000, {0x80, 40, 0}},  {900000, {0x90, 64, 60}},
                {1000000, {0x90, 43, 55}}, {1200000, {0x80, 43, 0}}, {2 * 923072 + 300000, {0x80, 64, 0}}};
    toy_until(t0 + 2 * bar);
    int64_t from = t0 + 2 * bar;
    for (size_t i = 0; i < 6; i++) {
        toy_until(from + KEYS[i].at);
        looper_capture(&loop, from + KEYS[i].at, KEYS[i].msg, 3, 81);
        if (i == 4) toy_until(from + bar - 50000);
    }
    looper_record(&loop, toy_now, toy_send, &toy_now);
    TEST_ASSERT_EQUAL(LOOPER_PLAYING, loop.state);
    TEST_ASSERT_EQUAL_UINT32(bar, loop.length_us);
    toy_until(t0 + 8 * bar);
    /* Handed over at bar 9, ordered as main.c does: 150 ms before. */
    int64_t at = t0 + 9 * bar;
    toy_until(at - LEAD);
    order('L', 0, at, (uint32_t)bar, (uint32_t)bar);
    int64_t before = at - 1;
    looper_tick(&loop, before, toy_send, &loop.due_us);
    looper_clear(&loop, toy_send, &at);
    run(at + 5 * bar - 1);

    TEST_ASSERT_NOT_NULL(note_after(at, 0x90 | LOOP_CH, 64)); /* the pad held over the bar line goes on */
    TEST_ASSERT_LESS_THAN_INT64(1000, note_after(at, 0x90 | LOOP_CH, 64)->at - at);
    int checked = 0;
    for (int i = 0; i < n_sent; i++) { /* every note of the last pass, in each of the deck's */
        if (!note_on(sent[i].msg) || sent[i].at < at - bar || sent[i].at >= at) continue;
        for (int pass = 1; pass <= 5; pass++) {
            const got_t *g = note_after(sent[i].at + pass * bar - 1000, sent[i].msg[0], sent[i].msg[1]);
            TEST_ASSERT_NOT_NULL(g);
            TEST_ASSERT_INT64_WITHIN(1000, sent[i].at + pass * bar, g->at);
            TEST_ASSERT_EQUAL(sent[i].msg[2], g->msg[2]);
        }
        checked++;
    }
    TEST_ASSERT_GREATER_THAN(8, checked); /* the kicks and hats, the bass, the pad */
    int per_pass[5] = {0};
    for (int i = 0; i < n_got; i++) {
        if (note_on(got[i].msg)) per_pass[(got[i].at - at) / bar]++;
    }
    TEST_ASSERT_EQUAL(checked + 1, per_pass[0]); /* + the pad picked up */
    for (int p = 1; p < 5; p++) TEST_ASSERT_EQUAL(checked, per_pass[p]);
}

static void test_settings_come_before_the_first_note(void)
{
    uint8_t program[2] = {0xc2, 81};
    deck_player_heard(10, program, 2);
    heard3(15, 0xb2, MIXER_WIDE_CC, 127);
    heard3(20, 0xb2, 91, 30);
    heard3(30, 0xb2, 99, 120); /* the filter's NRPN, then an RPN's data, not its */
    heard3(31, 0xb2, 98, 8);
    heard3(32, 0xb2, 38, 11);
    heard3(33, 0xb2, 6, 60);
    heard3(34, 0xb2, 101, 0);
    heard3(35, 0xb2, 6, 12);
    heard3(40, 0xb2, 7, 50);  /* the master volume: the synth's own */
    heard3(50, 0xb0, 91, 99); /* the live keys' */
    heard3(1000000, 0x92, 60, 80);
    heard3(1000100, 0x90, 70, 80); /* live keys aren't the song */
    heard3(1500000, 0x82, 60, 0);
    order('L', 1, 3000000, 2000000, 2000000);
    run(3000000);
    int prog = -1;
    int reverb = -1;
    int wide = -1;
    int nrpn = -1;
    int first = -1;
    int datas = 0;
    for (int i = 0; i < n_got; i++) {
        const uint8_t *m = got[i].msg;
        TEST_ASSERT_EQUAL(1, got[i].deck);
        if ((m[0] & 0x0f) == 2) {
            if (m[0] == 0xc2 && m[1] == 81) prog = i;
            if (m[0] == 0xb2 && m[1] == 91) reverb = m[2];
            if (m[0] == 0xb2 && m[1] == MIXER_WIDE_CC) wide = m[2];
            if (m[0] == 0xb2 && m[1] == 7) TEST_ASSERT_EQUAL(127, m[2]);
            if (m[0] == 0xb2 && m[1] == 6) {
                datas++;
                nrpn = i;
                TEST_ASSERT_EQUAL(60, m[2]);
                TEST_ASSERT_EQUAL(11, got[i - 1].msg[2]);
                TEST_ASSERT_EQUAL(98, got[i - 2].msg[1]);
                TEST_ASSERT_EQUAL(99, got[i - 3].msg[1]);
            }
            if (note_on(m)) first = i;
        }
        TEST_ASSERT_FALSE(note_on(m) && m[1] == 70);
    }
    TEST_ASSERT_EQUAL(30, reverb);
    TEST_ASSERT_EQUAL(127, wide); /* off first, for a song without it, then the song's own */
    TEST_ASSERT_EQUAL(1, datas);
    TEST_ASSERT_GREATER_THAN(prog, first);
    TEST_ASSERT_GREATER_THAN(nrpn, first);
    TEST_ASSERT_GREATER_THAN(0, prog);
}

static void load_one_note(int deck, int64_t at)
{
    heard3(at - 1000000, 0x92, 60, 80);
    heard3(at - 500000, 0x82, 60, 0);
    order('L', deck, at, 1000000, 1000000);
}

static void test_stop_play_and_another_tempo(void)
{
    load_one_note(0, 2000000);
    order('S', 1, 2000000, 0, 0); /* nothing on deck B: nothing happens */
    run(4249999);
    order('S', 0, 4250000, 0, 0); /* in the middle of the note */
    run(8000000);
    const got_t *last = &got[n_got - 1];
    TEST_ASSERT_EQUAL(0x82, last->msg[0]);
    TEST_ASSERT_EQUAL_INT64(4250000, last->at);
    TEST_ASSERT_EQUAL_INT64(INT64_MAX, deck_player_next());
    n_got = 0;
    order('P', 0, 9000000, 0, 800000); /* faster: the bar in 0.8 s */
    run(11400000 - 1);
    int ons = 0;
    for (int i = 0; i < n_got; i++) {
        if (!note_on(got[i].msg)) continue;
        TEST_ASSERT_EQUAL_INT64(9000000 + ons * 800000, got[i].at);
        ons++;
    }
    TEST_ASSERT_EQUAL(3, ons);
}

static void test_a_new_song_takes_the_old_ones_place(void)
{
    load_one_note(0, 2000000);
    run(2999999);
    heard3(3000000, 0x93, 72, 90);
    heard3(3200000, 0x83, 72, 0);
    order('L', 0, 4000000, 1000000, 1000000);
    run(3999999);
    TEST_ASSERT_NOT_NULL(note_after(3000000, 0x92, 60)); /* the old one up to the line */
    run(6000000);
    TEST_ASSERT_NULL(note_after(4000000, 0x92, 60));
    TEST_ASSERT_NOT_NULL(note_after(5000000, 0x93, 72));
}

static void test_long_ago_settings_outlive_the_notes(void)
{
    uint8_t program[2] = {0xc3, 38};
    deck_player_heard(0, program, 2);
    int64_t t = 1000;
    for (int i = 0; i < 150000; i++, t += 1000) heard3(t, i % 2 ? 0x82 : 0x92, 60, i % 2 ? 0 : 80);
    order('L', 0, t, 1000000, 1000000);
    run(t);
    bool found = false;
    for (int i = 0; i < n_got; i++) found |= got[i].msg[0] == 0xc3 && got[i].msg[1] == 38;
    TEST_ASSERT_TRUE(found);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_a_deck_plays_what_the_loop_played);
    RUN_TEST(test_settings_come_before_the_first_note);
    RUN_TEST(test_stop_play_and_another_tempo);
    RUN_TEST(test_a_new_song_takes_the_old_ones_place);
    RUN_TEST(test_long_ago_settings_outlive_the_notes);
    return UNITY_END();
}
