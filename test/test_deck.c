#include "deck.h"
#include "unity.h"

#define BAR 2000000

static decks_t d;
static const deck_clock_t QUIET = {0};

void setUp(void)
{
    decks_init(&d);
}

void tearDown(void)
{
}

static void load(int deck, int64_t loop, int64_t ahead)
{
    deck_line_t o;
    deck_load(&d, deck, loop, 2 * BAR, BAR, 0, ahead);
    deck_loaded(&d, 2 * BAR, BAR, 120, &o);
}

static void test_line_there_and_back(void)
{
    char line[DECK_LINE_MAX];
    deck_line_t in = {.what = 'L', .deck = 1, .at_us = 4294967295u, .len_us = 4294967295u, .bar_us = 1846144};
    deck_line_t out;
    deck_line_write(line, &in);
    TEST_ASSERT_TRUE(deck_line_read(line, &out));
    TEST_ASSERT_EQUAL('L', out.what);
    TEST_ASSERT_EQUAL(1, out.deck);
    TEST_ASSERT_EQUAL_UINT32(4294967295u, out.at_us);
    TEST_ASSERT_EQUAL_UINT32(1846144, out.bar_us);
    for (size_t i = 6; line[i]; i++) { /* any character wrong */
        char was = line[i];
        line[i] = was == '7' ? '8' : '7';
        TEST_ASSERT_FALSE(deck_line_read(line, &out));
        line[i] = was;
    }
    TEST_ASSERT_FALSE(deck_line_read("DECK  X 0 1 2 3 00", &out));
    TEST_ASSERT_FALSE(deck_line_read("DESK  beat", &out));
}

static void test_loads_at_a_bar_after_a_whole_pass(void)
{
    /* Changed long ago: the next bar line. */
    deck_load(&d, 0, 1000, 2 * BAR, BAR, 0, 5 * BAR);
    TEST_ASSERT_EQUAL_INT64(5 * BAR + 1000, d.load_us);
    TEST_ASSERT_EQUAL(DECK_LOADING, deck_show(&d, 0, 0));
    /* Asked again a scan later: the same line. */
    deck_load(&d, 0, 1000, 2 * BAR, BAR, 0, 5 * BAR + 1000);
    TEST_ASSERT_EQUAL_INT64(5 * BAR + 1000, d.load_us);
    /* A layer muted meanwhile: a pass of it as it is now first. */
    deck_load(&d, 0, 1000, 2 * BAR, BAR, 5 * BAR + 500, 5 * BAR + 500);
    TEST_ASSERT_EQUAL_INT64(7 * BAR + 1000, d.load_us);
}

static void test_a_playing_deck_is_the_clock(void)
{
    deck_clock_t c;
    TEST_ASSERT_FALSE(decks_clock(&d, 0, &c));
    load(1, 0, 3 * BAR);
    TEST_ASSERT_TRUE(decks_clock(&d, 0, &c));
    TEST_ASSERT_EQUAL_INT64(0, c.origin_us % BAR);
    TEST_ASSERT_EQUAL(120, c.bpm);
    TEST_ASSERT_EQUAL(DECK_PLAYING, deck_show(&d, 1, 0));
    TEST_ASSERT_EQUAL(DECK_EMPTY, deck_show(&d, 0, 0));
}

static void test_stops_at_a_bar_and_starts_again(void)
{
    deck_line_t o;
    TEST_ASSERT_FALSE(deck_play(&d, 0, &QUIET, 0, &o)); /* nothing on it */
    load(0, 0, BAR);
    TEST_ASSERT_TRUE(deck_play(&d, 0, &QUIET, 5 * BAR + 1, &o));
    TEST_ASSERT_EQUAL('S', o.what);
    TEST_ASSERT_EQUAL_UINT32(6 * BAR, o.at_us);
    TEST_ASSERT_FALSE(deck_play(&d, 0, &QUIET, 5 * BAR + 2, &o)); /* on its way */
    TEST_ASSERT_EQUAL(DECK_PLAYING, deck_show(&d, 0, 6 * BAR - 1));
    TEST_ASSERT_EQUAL(DECK_STOPPED, deck_show(&d, 0, 6 * BAR));
    TEST_ASSERT_TRUE(deck_play(&d, 0, &QUIET, 9 * BAR + 7, &o)); /* nothing else plays: at once */
    TEST_ASSERT_EQUAL('P', o.what);
    TEST_ASSERT_EQUAL_UINT32(9 * BAR + 7, o.at_us);
    TEST_ASSERT_EQUAL_UINT32(BAR, o.bar_us);
}

static void test_starts_in_time_with_what_plays(void)
{
    deck_line_t o;
    deck_clock_t c;
    load(0, 0, BAR);
    deck_play(&d, 0, &QUIET, 2 * BAR, &o); /* A stopped at 2 bars */
    /* The toy's own beat, faster. */
    deck_clock_t toy = {.origin_us = 100, .bar_us = 1500000, .bpm = 160};
    TEST_ASSERT_TRUE(deck_play(&d, 0, &toy, 4 * BAR, &o));
    TEST_ASSERT_EQUAL_UINT32(6 * 1500000 + 100, o.at_us);
    TEST_ASSERT_EQUAL_UINT32(1500000, o.bar_us);
    /* The other deck, made at 120, takes the playing one's tempo, not the toy's grid. */
    d.slot[1] = (deck_slot_t){.loaded = true, .own_bar_us = BAR, .own_bpm = 120};
    TEST_ASSERT_TRUE(deck_play(&d, 1, &QUIET, 10 * 1500000, &o));
    TEST_ASSERT_EQUAL_UINT32(10 * 1500000 + 100, o.at_us);
    TEST_ASSERT_EQUAL_UINT32(1500000, o.bar_us);
    /* A stops: B is the clock, on the same bars. */
    deck_play(&d, 0, &QUIET, 12 * 1500000, &o);
    TEST_ASSERT_TRUE(decks_clock(&d, 20 * 1500000, &c));
    TEST_ASSERT_EQUAL(160, c.bpm);
    TEST_ASSERT_EQUAL_INT64(100, c.origin_us % 1500000);
    /* Alone again it plays at its own tempo. */
    deck_play(&d, 1, &QUIET, 20 * 1500000, &o);
    TEST_ASSERT_TRUE(deck_play(&d, 1, &QUIET, 30 * 1500000, &o));
    TEST_ASSERT_EQUAL_UINT32(BAR, o.bar_us);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_line_there_and_back);
    RUN_TEST(test_loads_at_a_bar_after_a_whole_pass);
    RUN_TEST(test_a_playing_deck_is_the_clock);
    RUN_TEST(test_stops_at_a_bar_and_starts_again);
    RUN_TEST(test_starts_in_time_with_what_plays);
    return UNITY_END();
}
