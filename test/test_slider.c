#include "slider.h"

#include "unity.h"

#define MID 3114 /* TONE's */

static slider_t s;

void setUp(void)
{
    s = (slider_t){0};
}

void tearDown(void)
{
}

static int feed(int raw, int times)
{
    int moves = 0;
    for (int i = 0; i < times; i++) moves += slider_feed(&s, raw, MID);
    return moves;
}

static void test_the_first_reading_counts(void)
{
    TEST_ASSERT_TRUE(slider_feed(&s, MID, MID));
    TEST_ASSERT_EQUAL(2048, s.at);
}

/* TONE at rest on 2026-12-22: 3165, now and then a reading of 3220-3255 or 3090. */
static void test_a_jumping_reading_does_not_move_it(void)
{
    feed(3165, 100);
    int moves = 0;
    for (int i = 0; i < 50; i++) {
        moves += feed(i % 2 ? 3255 : 3090, 1);
        moves += feed(3165, 20);
    }
    TEST_ASSERT_EQUAL(0, moves);
}

static void test_it_follows_the_hand_to_both_ends(void)
{
    feed(MID, 10);
    for (int raw = MID; raw <= SLIDER_RAW; raw += 20) feed(raw, 1);
    feed(SLIDER_RAW, 100);
    TEST_ASSERT_EQUAL(SLIDER_RAW, s.at);
    TEST_ASSERT_EQUAL(0, feed(SLIDER_RAW, 100)); /* told once */
    for (int raw = SLIDER_RAW; raw >= 0; raw -= 20) feed(raw, 1);
    feed(0, 100);
    TEST_ASSERT_EQUAL(0, s.at);
    TEST_ASSERT_GREATER_THAN(0, feed(MID, 15)); /* there within 0.15 s, but for the last step */
    TEST_ASSERT_INT_WITHIN(400, 2048, s.at);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_the_first_reading_counts);
    RUN_TEST(test_a_jumping_reading_does_not_move_it);
    RUN_TEST(test_it_follows_the_hand_to_both_ends);
    return UNITY_END();
}
