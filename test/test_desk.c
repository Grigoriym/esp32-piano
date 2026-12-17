#include "desk.h"
#include "unity.h"

static desk_t d;

void setUp(void)
{
    desk_init(&d);
}

void tearDown(void)
{
}

static desk_action_t ev(uint8_t s, uint8_t n, uint8_t v, int64_t t)
{
    uint8_t m[3] = {s, n, v};
    return desk_event(&d, m, t);
}

static void test_left_pads_mute_layers(void)
{
    desk_action_t a = ev(0x90, 3, 0x7f, 0);
    TEST_ASSERT_EQUAL(DESK_MUTE, a.kind);
    TEST_ASSERT_EQUAL(2, a.layer);
    TEST_ASSERT_EQUAL(DESK_NONE, ev(0x90, 3, 0, 0).kind); /* its release */
    TEST_ASSERT_EQUAL(DESK_NONE, ev(0x90, 5, 0x7f, 0).kind);
}

static void test_buttons(void)
{
    TEST_ASSERT_EQUAL(DESK_RECORD, ev(0x90, 0x0f, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_RECORD, ev(0x90, 0x23, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_REPLAY, ev(0x90, 0x0e, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_UNDO, ev(0x90, 0x26, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_BEAT, ev(0x90, 0x15, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_METRO, ev(0x90, 0x16, 0x7f, 0).kind);
}

static void test_faders_and_crossfader(void)
{
    for (size_t i = 0; i < DESK_LAYERS; i++) TEST_ASSERT_EQUAL(127, desk_level(&d, i));
    TEST_ASSERT_EQUAL(DESK_LEVELS, ev(0xb0, 0x39, 64, 0).kind); /* right volume fader: layer 2 */
    TEST_ASSERT_EQUAL(64, desk_level(&d, 1));
    ev(0xb0, 0x37, 10, 0); /* left bass knob: layer 3 */
    TEST_ASSERT_EQUAL(10, desk_level(&d, 2));
    ev(0xb0, 0x38, 0, 0); /* crossfader left: layers 3-4 out */
    TEST_ASSERT_EQUAL(127, desk_level(&d, 0));
    TEST_ASSERT_EQUAL(0, desk_level(&d, 3));
    ev(0xb0, 0x38, 127, 0); /* right: layers 1-2 out */
    TEST_ASSERT_EQUAL(0, desk_level(&d, 0));
    TEST_ASSERT_EQUAL(127, desk_level(&d, 3));
    ev(0xb0, 0x38, 64, 0);
    TEST_ASSERT_EQUAL(127, desk_level(&d, 0));
    TEST_ASSERT_EQUAL(127, desk_level(&d, 3));
}

static void test_jog_bends_and_springs_back(void)
{
    TEST_ASSERT_EQUAL(DESK_BEND, ev(0xb0, 0x30, 0x01, 0).kind);
    ev(0xb0, 0x30, 0x01, 10000);
    TEST_ASSERT_EQUAL(2 * DESK_BEND_STEP, d.bend);
    ev(0xb0, 0x31, 0x7f, 20000);
    TEST_ASSERT_EQUAL(DESK_BEND_STEP, d.bend);
    TEST_ASSERT_FALSE(desk_bend_release(&d, 100000));
    TEST_ASSERT_TRUE(desk_bend_release(&d, 20000 + DESK_BEND_IDLE_US));
    TEST_ASSERT_EQUAL(0, d.bend);
    TEST_ASSERT_FALSE(desk_bend_release(&d, 1000000));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_left_pads_mute_layers);
    RUN_TEST(test_buttons);
    RUN_TEST(test_faders_and_crossfader);
    RUN_TEST(test_jog_bends_and_springs_back);
    return UNITY_END();
}
