#include <stdio.h>

#include "keymap.h"
#include "midi_rec.h"
#include "rhythm.h"
#include "unity.h"

#define DUBSTEP 1
#define EDM     3

static rhythm_t r;
static midi_rec_t rec;

void setUp(void)
{
    r = (rhythm_t){0};
    memset(&rec, 0, sizeof(rec));
}

void tearDown(void)
{
}

/* Runs the beat from t to t_end in 1 ms ticks, like the scan loop. */
static void run(int64_t t, int64_t t_end)
{
    for (; t <= t_end; t += 1000) rhythm_tick(&r, t, midi_rec, &rec);
}

/* Drum note ons of note in rec from entry from on. */
static size_t count_on(size_t from, uint8_t note)
{
    size_t n = 0;
    for (size_t i = from; i < rec.n; i++)
        n += rec.e[i].len == 3 && rec.e[i].msg[0] == (0x90 | DRUM_CH) && rec.e[i].msg[1] == note;
    return n;
}

static void test_every_pattern_is_one_bar_of_hits(void)
{
    for (size_t i = 0; i < RHYTHM_STYLES; i++) {
        const rhythm_style_t *s = rhythm_style(i);
        TEST_ASSERT_EQUAL_MESSAGE(0, s->steps % s->steps_per_beat, s->name);
        TEST_ASSERT_NOT_EQUAL(0, s->lane[0].note);
        for (size_t l = 0; l < RHYTHM_LANES; l++) {
            if (!s->lane[l].note) continue;
            TEST_ASSERT_EQUAL_MESSAGE(s->steps, strlen(s->lane[l].hits), s->name);
            TEST_ASSERT_EQUAL_MESSAGE(s->steps, strspn(s->lane[l].hits, ".xX"), s->name);
        }
    }
}

static void test_edm_buttons_have_edm_beats(void)
{
    TEST_ASSERT_EQUAL_STRING("MONDAY", rhythm_style(EDM_STYLE)->name);
    TEST_ASSERT_EQUAL(16, rhythm_bar_steps(rhythm_style(EDM_STYLE))); /* a 2-bar pattern, 1-bar bars */
    TEST_ASSERT_EQUAL_STRING("BREAKS", rhythm_style(EDM_STYLE_2)->name);
    TEST_ASSERT_EQUAL_STRING("TECHNO", rhythm_style(EDM_STYLE_3)->name);
    TEST_ASSERT_EQUAL_STRING("DUBSTEP", rhythm_style(EDM_STYLE_4)->name);
    TEST_ASSERT_EQUAL(130, rhythm_style(EDM_STYLE_3)->bpm);
}

static void test_dubstep_starts_with_kick_and_hat_then_hat_an_eighth_later(void)
{
    rhythm_toggle(&r, DUBSTEP, 0, midi_rec, &rec);
    rhythm_tick(&r, 0, midi_rec, &rec);
    /* log, kick, hat (accent) */
    TEST_ASSERT_EQUAL(3, rec.n);
    TEST_ASSERT_EQUAL_HEX8(0x90 | DRUM_CH, rec.e[1].msg[0]);
    TEST_ASSERT_EQUAL(36, rec.e[1].msg[1]);
    TEST_ASSERT_EQUAL(127, rec.e[1].msg[2]); /* accent */
    TEST_ASSERT_EQUAL(42, rec.e[2].msg[1]);
    TEST_ASSERT_EQUAL(110, rec.e[2].msg[2]);
    int64_t step = rhythm_step_us(rhythm_style(DUBSTEP));
    TEST_ASSERT_EQUAL(60000000 / 140 / 4, step);
    run(1000, 2 * step - 1000);
    /* step 1: offs for kick and hat, nothing on */
    TEST_ASSERT_EQUAL(5, rec.n);
    TEST_ASSERT_EQUAL_HEX8(0x80 | DRUM_CH, rec.e[3].msg[0]);
    TEST_ASSERT_EQUAL_HEX8(0x80 | DRUM_CH, rec.e[4].msg[0]);
    run(2 * step, 2 * step);
    TEST_ASSERT_EQUAL(1, count_on(5, 42));
}

typedef struct {
    int open[128];
} count_t;

static count_t cnt;

static void count(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    (void)what;
    (void)ctx;
    if (len != 3) return;
    TEST_ASSERT_EQUAL(DRUM_CH, msg[0] & 0x0f);
    if ((msg[0] & 0xf0) == 0x90) cnt.open[msg[1]]++;
    if ((msg[0] & 0xf0) == 0x80) cnt.open[msg[1]]--;
    TEST_ASSERT_TRUE(cnt.open[msg[1]] == 0 || cnt.open[msg[1]] == 1);
}

static void test_every_style_stops_every_hit(void)
{
    for (size_t i = 0; i < RHYTHM_STYLES; i++) {
        cnt = (count_t){0};
        r = (rhythm_t){0};
        rhythm_toggle(&r, i, 0, count, NULL);
        for (int64_t t = 0; t < 5000000; t += 1000) rhythm_tick(&r, t, count, NULL);
        rhythm_toggle(&r, i, 5000000, count, NULL);
        TEST_ASSERT_FALSE(r.on);
        for (size_t n = 0; n < 128; n++) TEST_ASSERT_EQUAL_MESSAGE(0, cnt.open[n], rhythm_style(i)->name);
    }
}

static void test_silent_once_stopped(void)
{
    rhythm_toggle(&r, DUBSTEP, 0, midi_rec, &rec);
    run(0, 0);
    rhythm_toggle(&r, DUBSTEP, 1000, midi_rec, &rec);
    size_t n = rec.n;
    run(2000, 2000000);
    TEST_ASSERT_EQUAL(n, rec.n);
}

static void test_edm_beat_is_loud(void)
{
    rhythm_toggle(&r, EDM, 0, midi_rec, &rec);
    rhythm_tick(&r, 0, midi_rec, &rec);
    TEST_ASSERT_EQUAL(1, count_on(0, 36));
    for (size_t i = 0; i < rec.n; i++) {
        if (rec.e[i].len == 3 && rec.e[i].msg[1] == 36) TEST_ASSERT_EQUAL(127, rec.e[i].msg[2]);
    }
}

/* Beats play from bits since 2026-12-19 (beat_edit.h): each step must still send the toy's lanes, in
 * their order, at their loudness (MONDAY's closed hat after its open one cuts it). */
static void test_every_toy_beat_plays_its_lanes_in_order(void)
{
    for (size_t i = 0; i < RHYTHM_STYLES; i++) {
        const rhythm_style_t *s = rhythm_style(i);
        r = (rhythm_t){0};
        rhythm_toggle(&r, i, 0, midi_rec, &rec);
        for (int step = 0; step < s->steps; step++) {
            memset(&rec, 0, sizeof(rec));
            rhythm_tick(&r, r.next_us, midi_rec, &rec);
            size_t at = 0;
            while (at < rec.n && rec.e[at].msg[0] == (0x80 | DRUM_CH)) at++;
            for (size_t l = 0; l < RHYTHM_LANES; l++) {
                if (!s->lane[l].note || s->lane[l].hits[step] == '.') continue;
                TEST_ASSERT_TRUE_MESSAGE(at < rec.n, s->name);
                TEST_ASSERT_EQUAL_MESSAGE(s->lane[l].note, rec.e[at].msg[1], s->name);
                TEST_ASSERT_EQUAL(s->lane[l].hits[step] == 'X' ? s->accent : s->velocity, rec.e[at].msg[2]);
                at++;
            }
            TEST_ASSERT_EQUAL_MESSAGE(rec.n, at, s->name);
        }
    }
}

static void test_the_step_shown_is_the_one_sounding(void)
{
    TEST_ASSERT_EQUAL(-1, rhythm_step_at(&r, 0));
    int64_t step = rhythm_step_us(rhythm_style(EDM)); /* 32 steps */
    rhythm_toggle(&r, EDM, 1000000, midi_rec, &rec);
    /* Sent 150 ms ahead, as main.c does. */
    for (int64_t t = 1000000; t < 1000000 + 40 * step; t += 1000) {
        rhythm_tick(&r, t + 150000, midi_rec, &rec);
        TEST_ASSERT_EQUAL((t - 1000000) / step % 32, rhythm_step_at(&r, t));
        rec.n = 0;
    }
}

/* A song on a deck: every beat at its tempo, falling in with its bars. */
static void test_a_deck_sets_the_tempo_and_the_place(void)
{
    r.lock_bpm = 120;
    for (size_t i = 0; i < RHYTHM_BEATS; i++) TEST_ASSERT_EQUAL(120, rhythm_now(&r, i).bpm);
    const int64_t bar = 2000000; /* 125 ms a step */
    for (size_t style = 0; style < RHYTHM_STYLES; style++) {
        r.on = false;
        rhythm_toggle(&r, style, 0, midi_rec, &rec);
        rhythm_align(&r, 1000, bar, 1000 + 3 * bar + 125001);
        TEST_ASSERT_EQUAL_INT64(1000 + 3 * bar + 250000, r.next_us);
        TEST_ASSERT_EQUAL((rhythm_now(&r, style).steps == 32 ? 16 : 0) + 2, r.step);
        rhythm_align(&r, 1000, bar, 1000 - bar); /* a deck about to start */
        TEST_ASSERT_EQUAL_INT64(1000 - bar, r.next_us);
        TEST_ASSERT_EQUAL(0, r.step % 16);
    }
    r.lock_bpm = 0;
    TEST_ASSERT_EQUAL(rhythm_style(0)->bpm, rhythm_now(&r, 0).bpm);
}

/* SELECT under a playing loop: at the loop's tempo, from its next bar line on, and still on it minutes later. */
static void test_a_beat_under_a_loop_starts_on_its_bar_line(void)
{
    for (size_t style = 0; style < RHYTHM_STYLES; style++) {
        r = (rhythm_t){.loop_bpm = 124};
        rhythm_style_t s = rhythm_now(&r, style);
        TEST_ASSERT_EQUAL(124, s.bpm);
        const int64_t bar = rhythm_bar_steps(&s) * rhythm_step_us(&s);
        const int64_t loop = 7000;
        rhythm_toggle(&r, style, 0, midi_rec, &rec);
        rhythm_align_bar(&r, loop, bar, loop + bar + 1); /* just past a line: the next one */
        TEST_ASSERT_EQUAL_INT64(loop + 2 * bar, r.next_us);
        TEST_ASSERT_EQUAL(0, r.step);
        rhythm_align_bar(&r, loop, bar, loop + 2 * bar); /* right on one: that one */
        TEST_ASSERT_EQUAL_INT64(loop + 2 * bar, r.next_us);
        rhythm_align_bar(&r, loop, bar, loop - bar / 2); /* a loop still to start */
        TEST_ASSERT_EQUAL_INT64(loop, r.next_us);
        rec.n = 0;
        rhythm_tick(&r, loop - 1, midi_rec, &rec);
        TEST_ASSERT_EQUAL(0, rec.n); /* quiet until then */
        for (int i = 0; i < 100 * rhythm_bar_steps(&s); i++) {
            rhythm_tick(&r, r.next_us, midi_rec, &rec);
            rec.n = 0;
        }
        TEST_ASSERT_EQUAL_INT64(loop + 100 * bar, r.next_us);
        rhythm_toggle(&r, style, 0, midi_rec, &rec); /* stopped: its own tempo again */
        TEST_ASSERT_EQUAL(rhythm_style(style)->bpm, rhythm_now(&r, style).bpm);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_every_pattern_is_one_bar_of_hits);
    RUN_TEST(test_edm_buttons_have_edm_beats);
    RUN_TEST(test_dubstep_starts_with_kick_and_hat_then_hat_an_eighth_later);
    RUN_TEST(test_every_style_stops_every_hit);
    RUN_TEST(test_every_toy_beat_plays_its_lanes_in_order);
    RUN_TEST(test_the_step_shown_is_the_one_sounding);
    RUN_TEST(test_silent_once_stopped);
    RUN_TEST(test_edm_beat_is_loud);
    RUN_TEST(test_a_deck_sets_the_tempo_and_the_place);
    RUN_TEST(test_a_beat_under_a_loop_starts_on_its_bar_line);
    return UNITY_END();
}
