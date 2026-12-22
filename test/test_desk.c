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
    TEST_ASSERT_EQUAL(DESK_REPLAY, ev(0x90, 0x0e, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_UNDO, ev(0x90, 0x26, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_BEAT, ev(0x90, 0x15, 0x7f, 0).kind);
    TEST_ASSERT_EQUAL(DESK_METRO, ev(0x90, 0x16, 0x7f, 0).kind);
}

static void test_deck_buttons(void)
{
    static const struct {
        uint8_t note;
        desk_kind_t kind;
        int deck;
    } B[] = {{0x11, DESK_LOAD, 0}, {0x25, DESK_LOAD, 1}, {0x0f, DESK_PLAY, 0}, {0x23, DESK_PLAY, 1}};
    for (size_t i = 0; i < 4; i++) {
        desk_action_t a = ev(0x90, B[i].note, 0x7f, 0);
        TEST_ASSERT_EQUAL(B[i].kind, a.kind);
        TEST_ASSERT_EQUAL(B[i].deck, a.deck);
        TEST_ASSERT_EQUAL(DESK_NONE, ev(0x90, B[i].note, 0, 0).kind);
    }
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
    RUN_TEST(test_deck_buttons);
    RUN_TEST(test_jog_bends_and_springs_back);
    return UNITY_END();
}
