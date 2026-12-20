#include <string.h>

#include "beat_edit.h"
#include "keymap.h"
#include "midi_rec.h"
#include "unity.h"

#define TECHNO 0
#define BREAKS 2
#define MONDAY 3 /* two bars */
#define KICK   0
#define CLAP   2

static rhythm_t r;
static beat_edit_t e;
static midi_rec_t rec;

void setUp(void)
{
    memset(&r, 0, sizeof(r));
    memset(&e, 0, sizeof(e));
    memset(&rec, 0, sizeof(rec));
}

void tearDown(void)
{
}

static uint32_t hits(size_t style, size_t drum)
{
    rhythm_beat_t b;
    rhythm_beat(&r, style, &b);
    return b.hits[drum];
}

static beat_edit_result_t key(size_t style, int n) /* the key's number on the piano, 1-32 */
{
    return beat_edit_key(&e, &r, style, (size_t)n - 1);
}

static size_t note_ons(uint8_t note)
{
    size_t n = 0;
    for (size_t i = 0; i < rec.n; i++)
        n += rec.e[i].len == 3 && rec.e[i].msg[0] == (0x90 | DRUM_CH) && rec.e[i].msg[1] == note;
    return n;
}

/* The page's first lesson: kick on 1 5 9 13, clap on 5 and 13, and it plays. */
static void test_a_beat_from_empty_plays(void)
{
    TEST_ASSERT_EQUAL(BEAT_EDIT_CHANGED, key(BREAKS, 32));
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) TEST_ASSERT_EQUAL(0, hits(BREAKS, d));
    TEST_ASSERT_EQUAL(BEAT_EDIT_PICKED, key(BREAKS, 17));
    for (int k = 1; k <= 13; k += 4) TEST_ASSERT_EQUAL(BEAT_EDIT_CHANGED, key(BREAKS, k));
    TEST_ASSERT_EQUAL(BEAT_EDIT_PICKED, key(BREAKS, 19));
    key(BREAKS, 5);
    key(BREAKS, 13);
    TEST_ASSERT_EQUAL_HEX32(0x1111, hits(BREAKS, KICK));
    TEST_ASSERT_EQUAL_HEX32(0x1010, hits(BREAKS, CLAP));
    TEST_ASSERT_TRUE(rhythm_is_own(&r, BREAKS));
    TEST_ASSERT_FALSE(rhythm_is_own(&r, TECHNO)); /* the other buttons keep theirs */

    rhythm_toggle(&r, BREAKS, 0, midi_rec, &rec);
    int64_t bar = 16 * rhythm_step_us(rhythm_style(BREAKS));
    for (int64_t t = 0; t < bar; t += 1000) rhythm_tick(&r, t, midi_rec, &rec);
    TEST_ASSERT_EQUAL(4, note_ons(36));
    TEST_ASSERT_EQUAL(2, note_ons(39));
    TEST_ASSERT_EQUAL(0, note_ons(42));
}

static void test_a_step_pressed_again_is_off_and_the_toys_beat_is_not_own(void)
{
    uint32_t was = hits(TECHNO, KICK);
    key(TECHNO, 3);
    TEST_ASSERT_EQUAL_HEX32(was | 1u << 2, hits(TECHNO, KICK));
    key(TECHNO, 3);
    TEST_ASSERT_EQUAL_HEX32(was, hits(TECHNO, KICK));
    TEST_ASSERT_FALSE(rhythm_is_own(&r, TECHNO));
}

static void test_undo_goes_back_and_forward(void)
{
    uint32_t was = hits(BREAKS, KICK);
    TEST_ASSERT_EQUAL(BEAT_EDIT_NONE, key(BREAKS, 30)); /* nothing yet */
    key(BREAKS, 32);
    TEST_ASSERT_EQUAL(0, hits(BREAKS, KICK));
    TEST_ASSERT_EQUAL(BEAT_EDIT_NONE, key(TECHNO, 30)); /* another beat: not its change */
    key(BREAKS, 30);
    TEST_ASSERT_EQUAL_HEX32(was, hits(BREAKS, KICK));
    TEST_ASSERT_FALSE(rhythm_is_own(&r, BREAKS));
    key(BREAKS, 30);
    TEST_ASSERT_EQUAL(0, hits(BREAKS, KICK));
}

static void test_the_original_comes_back_and_can_be_undone(void)
{
    uint32_t was = hits(BREAKS, KICK);
    TEST_ASSERT_EQUAL(BEAT_EDIT_NONE, key(BREAKS, 31)); /* it is the original */
    key(BREAKS, 2);
    key(BREAKS, 31);
    TEST_ASSERT_EQUAL_HEX32(was, hits(BREAKS, KICK));
    key(BREAKS, 30);
    TEST_ASSERT_EQUAL_HEX32(was | 2, hits(BREAKS, KICK));
}

static void test_the_bar_key_reaches_the_second_bar_of_a_two_bar_beat(void)
{
    TEST_ASSERT_EQUAL(BEAT_EDIT_NONE, key(BREAKS, 28)); /* one bar */
    uint32_t was = hits(MONDAY, KICK);
    key(MONDAY, 2);
    TEST_ASSERT_EQUAL_HEX32(was | 1u << 1, hits(MONDAY, KICK));
    TEST_ASSERT_EQUAL(BEAT_EDIT_BAR, key(MONDAY, 28));
    TEST_ASSERT_EQUAL(1, beat_edit_bar(&e, &r, MONDAY));
    key(MONDAY, 2);
    TEST_ASSERT_EQUAL_HEX32(was | 1u << 1 | 1u << 17, hits(MONDAY, KICK));
    TEST_ASSERT_EQUAL(0, beat_edit_bar(&e, &r, BREAKS)); /* a one-bar beat stays on its bar */
    key(BREAKS, 16);
    TEST_ASSERT_EQUAL_HEX32(1u << 15, hits(BREAKS, KICK) & 0xffff8000);
}

static void test_spare_keys_do_nothing(void)
{
    TEST_ASSERT_EQUAL(BEAT_EDIT_NONE, key(BREAKS, 27));
    TEST_ASSERT_EQUAL(0, r.own_set);
}

/* A drum switched off while it sounds still gets its note off. */
static void test_a_hit_removed_while_it_sounds_is_stopped(void)
{
    rhythm_toggle(&r, TECHNO, 0, midi_rec, &rec);
    rhythm_tick(&r, 0, midi_rec, &rec);
    key(TECHNO, 1);
    rhythm_tick(&r, rhythm_step_us(rhythm_style(TECHNO)), midi_rec, &rec);
    int offs = 0;
    for (size_t i = 0; i < rec.n; i++)
        offs += rec.e[i].len == 3 && rec.e[i].msg[0] == (0x80 | DRUM_CH) && rec.e[i].msg[1] == 36;
    TEST_ASSERT_EQUAL(1, offs);
}

/* A beat from the PC's list keeps its tempo, length and loudness on another button, and undo takes it back. */
static void test_a_beat_from_the_list_on_another_button(void)
{
    rhythm_beat_t b;
    rhythm_beat(&r, MONDAY, &b);
    b.bpm = 100;
    strcpy(b.name, "Beat 1");
    beat_edit_put(&e, &r, TECHNO, &b);
    rhythm_style_t now = rhythm_now(&r, TECHNO);
    TEST_ASSERT_EQUAL(100, now.bpm);
    TEST_ASSERT_EQUAL(32, now.steps);
    TEST_ASSERT_EQUAL(rhythm_style(MONDAY)->velocity, now.velocity);
    TEST_ASSERT_EQUAL_STRING("TECHNO", now.name);
    TEST_ASSERT_EQUAL(BEAT_EDIT_BAR, key(TECHNO, 28)); /* two bars now */
    TEST_ASSERT_EQUAL(BEAT_EDIT_CHANGED, key(TECHNO, 32));
    TEST_ASSERT_EQUAL(100, rhythm_now(&r, TECHNO).bpm); /* empty, but still its tempo */
    beat_edit_put(&e, &r, TECHNO, &b);
    key(TECHNO, 30);
    TEST_ASSERT_EQUAL(0, hits(TECHNO, KICK));
    beat_edit_put(&e, &r, TECHNO, NULL);
    TEST_ASSERT_FALSE(rhythm_is_own(&r, TECHNO));
    TEST_ASSERT_EQUAL(130, rhythm_now(&r, TECHNO).bpm);
}

/* A one-bar beat put under a two-bar one while its second bar plays. */
static void test_a_shorter_beat_while_playing(void)
{
    rhythm_beat_t b;
    rhythm_beat(&r, TECHNO, &b);
    rhythm_toggle(&r, MONDAY, 0, midi_rec, &rec);
    for (int i = 0; i < 20; i++) rhythm_tick(&r, r.next_us, midi_rec, &rec);
    TEST_ASSERT_EQUAL(20, r.step);
    beat_edit_put(&e, &r, MONDAY, &b);
    TEST_ASSERT_EQUAL(4, r.step);
    for (int i = 0; i < 40; i++) {
        memset(&rec, 0, sizeof(rec));
        rhythm_tick(&r, r.next_us, midi_rec, &rec);
        TEST_ASSERT_LESS_THAN(16, r.step);
    }
}

static void test_key_26_is_the_rumble(void)
{
    TEST_ASSERT_EQUAL(BEAT_EDIT_PICKED, key(TECHNO, 25));
    TEST_ASSERT_EQUAL_STRING("claves", rhythm_drum_name((size_t)e.drum));
    TEST_ASSERT_EQUAL(BEAT_EDIT_PICKED, key(TECHNO, 26));
    TEST_ASSERT_EQUAL_STRING("rumble", rhythm_drum_name((size_t)e.drum));
    key(TECHNO, 2);
    rhythm_toggle(&r, TECHNO, 0, midi_rec, &rec);
    for (int i = 0; i < 2; i++) rhythm_tick(&r, r.next_us, midi_rec, &rec);
    TEST_ASSERT_EQUAL(1, note_ons(35));
}

/* One turn of the knob is many steps: undo takes the whole turn back. */
static void test_the_tempo_knob(void)
{
    TEST_ASSERT_TRUE(beat_edit_tempo(&e, &r, TECHNO, 140, false));
    TEST_ASSERT_TRUE(beat_edit_tempo(&e, &r, TECHNO, 141, true));
    TEST_ASSERT_TRUE(beat_edit_tempo(&e, &r, TECHNO, 150, true));
    TEST_ASSERT_FALSE(beat_edit_tempo(&e, &r, TECHNO, 150, true));
    TEST_ASSERT_EQUAL(150, rhythm_now(&r, TECHNO).bpm);
    TEST_ASSERT_EQUAL_HEX32(0x1111, hits(TECHNO, KICK)); /* the steps stay */
    key(TECHNO, 30);
    TEST_ASSERT_EQUAL(130, rhythm_now(&r, TECHNO).bpm);
    TEST_ASSERT_FALSE(rhythm_is_own(&r, TECHNO));
    beat_edit_tempo(&e, &r, TECHNO, 1000, false);
    TEST_ASSERT_EQUAL(RHYTHM_BPM_MAX, rhythm_now(&r, TECHNO).bpm);
}

/* Turned while it plays: the next step comes at its time, the one after at the new tempo. */
static void test_the_tempo_changes_while_it_plays(void)
{
    rhythm_toggle(&r, TECHNO, 0, midi_rec, &rec);
    rhythm_tick(&r, 0, midi_rec, &rec);
    int64_t next = r.next_us;
    beat_edit_tempo(&e, &r, TECHNO, 100, false);
    TEST_ASSERT_EQUAL_INT64(next, r.next_us);
    rhythm_tick(&r, next, midi_rec, &rec);
    TEST_ASSERT_EQUAL_INT64(next + 150000, r.next_us);
}

/* The draft: made, copied from a button and undone, with every button's beat as it was. */
static void test_the_draft_leaves_the_buttons_alone(void)
{
    e.button = MONDAY;
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) TEST_ASSERT_EQUAL(0, hits(RHYTHM_DRAFT, d));
    key(RHYTHM_DRAFT, 1);
    TEST_ASSERT_EQUAL_HEX32(1, hits(RHYTHM_DRAFT, KICK));
    TEST_ASSERT_EQUAL(BEAT_EDIT_CHANGED, key(RHYTHM_DRAFT, 31));
    TEST_ASSERT_EQUAL_HEX32(hits(MONDAY, KICK), hits(RHYTHM_DRAFT, KICK));
    TEST_ASSERT_EQUAL(32, rhythm_now(&r, RHYTHM_DRAFT).steps);
    key(RHYTHM_DRAFT, 2);
    TEST_ASSERT_NOT_EQUAL(hits(MONDAY, KICK), hits(RHYTHM_DRAFT, KICK));
    beat_edit_tempo(&e, &r, RHYTHM_DRAFT, 99, false);
    TEST_ASSERT_EQUAL(130, rhythm_now(&r, MONDAY).bpm);
    for (size_t i = 0; i < RHYTHM_STYLES; i++) TEST_ASSERT_FALSE(rhythm_is_own(&r, i));
    key(RHYTHM_DRAFT, 32);
    TEST_ASSERT_EQUAL(0, hits(RHYTHM_DRAFT, KICK));
}

/* RADIO while a two-bar beat plays its second bar: the draft goes on in the same place, every hit stopped. */
static void test_the_draft_takes_over_in_time(void)
{
    key(RHYTHM_DRAFT, 5);
    rhythm_toggle(&r, MONDAY, 0, midi_rec, &rec);
    for (int i = 0; i < 20; i++) rhythm_tick(&r, r.next_us, midi_rec, &rec);
    int64_t next = r.next_us;
    rhythm_switch(&r, RHYTHM_DRAFT);
    TEST_ASSERT_EQUAL(4, r.step);
    memset(&rec, 0, sizeof(rec));
    rhythm_tick(&r, next, midi_rec, &rec);
    TEST_ASSERT_EQUAL(1, note_ons(36));
    rhythm_tick(&r, r.next_us, midi_rec, &rec);
    TEST_ASSERT_EQUAL(0, r.sounding);
    rhythm_toggle(&r, RHYTHM_DRAFT, 0, midi_rec, &rec);
    rhythm_switch(&r, TECHNO); /* stopped: nothing */
    TEST_ASSERT_EQUAL(RHYTHM_DRAFT, r.style);
}

static void test_key_29_keeps(void)
{
    TEST_ASSERT_EQUAL(BEAT_EDIT_KEEP, key(TECHNO, 29));
    TEST_ASSERT_FALSE(rhythm_is_own(&r, TECHNO));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_a_beat_from_empty_plays);
    RUN_TEST(test_a_step_pressed_again_is_off_and_the_toys_beat_is_not_own);
    RUN_TEST(test_undo_goes_back_and_forward);
    RUN_TEST(test_the_original_comes_back_and_can_be_undone);
    RUN_TEST(test_the_bar_key_reaches_the_second_bar_of_a_two_bar_beat);
    RUN_TEST(test_spare_keys_do_nothing);
    RUN_TEST(test_a_hit_removed_while_it_sounds_is_stopped);
    RUN_TEST(test_a_beat_from_the_list_on_another_button);
    RUN_TEST(test_a_shorter_beat_while_playing);
    RUN_TEST(test_key_26_is_the_rumble);
    RUN_TEST(test_the_tempo_knob);
    RUN_TEST(test_the_tempo_changes_while_it_plays);
    RUN_TEST(test_the_draft_leaves_the_buttons_alone);
    RUN_TEST(test_the_draft_takes_over_in_time);
    RUN_TEST(test_key_29_keeps);
    return UNITY_END();
}
