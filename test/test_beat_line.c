#include <string.h>

#include "beat_line.h"
#include "unity.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static rhythm_beat_t beat(void)
{
    rhythm_beat_t b = {.bpm = 128, .steps = 32, .from = 7, .name = "My big beat 01"};
    b.hits[0] = 0x80001111;
    b.loud[0] = 0x80000001;
    b.hits[8] = 0xffffffff;
    return b;
}

static void test_a_beat_comes_back_as_it_was(void)
{
    char line[BEAT_LINE_MAX];
    rhythm_beat_t in = beat();
    rhythm_beat_t out;
    size_t style = 99;
    beat_line_write(line, 3, &in);
    TEST_ASSERT_EQUAL(BEAT_LINE_BEAT, beat_line_read(line, &style, &out));
    TEST_ASSERT_EQUAL(3, style);
    TEST_ASSERT_EQUAL_MEMORY(&in, &out, sizeof(in));
    in.name[0] = 0;
    beat_line_write(line, 0, &in);
    TEST_ASSERT_EQUAL(BEAT_LINE_BEAT, beat_line_read(line, &style, &out));
    TEST_ASSERT_EQUAL_STRING("", out.name);
}

static void test_the_original(void)
{
    char line[BEAT_LINE_MAX];
    rhythm_beat_t out;
    size_t style = 99;
    beat_line_write(line, 5, NULL);
    TEST_ASSERT_EQUAL(BEAT_LINE_ORIGINAL, beat_line_read(line, &style, &out));
    TEST_ASSERT_EQUAL(5, style);
}

/* What the cable does to it: any one character changed, or the end missing. */
static void test_garbled_lines_are_refused(void)
{
    char line[BEAT_LINE_MAX];
    rhythm_beat_t in = beat();
    rhythm_beat_t out;
    size_t style;
    beat_line_write(line, 3, &in);
    size_t n = strlen(line);
    for (size_t i = 0; i < n; i++) {
        char was = line[i];
        line[i] = (char)(was ^ 1);
        TEST_ASSERT_EQUAL(BEAT_LINE_BAD, beat_line_read(line, &style, &out));
        line[i] = was;
        line[i] = 0;
        TEST_ASSERT_EQUAL(BEAT_LINE_BAD, beat_line_read(line, &style, &out));
        line[i] = was;
    }
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, beat_line_read("", &style, &out));
}

static beat_line_t sent(const rhythm_beat_t *b)
{
    char line[BEAT_LINE_MAX];
    rhythm_beat_t out;
    size_t style;
    beat_line_write(line, 0, b);
    return beat_line_read(line, &style, &out);
}

/* A whole line with a beat the toy can't play. */
static void test_unplayable_beats_are_refused(void)
{
    rhythm_beat_t b = beat();
    b.steps = 16; /* with hits past the 16th */
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, sent(&b));
    b = beat();
    b.steps = 24;
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, sent(&b));
    b = beat();
    b.bpm = 0;
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, sent(&b));
    b = beat();
    b.bpm = RHYTHM_BPM_MAX + 1;
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, sent(&b));
    b = beat();
    b.from = RHYTHM_STYLES;
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, sent(&b));
    b = beat();
    b.loud[1] = 1; /* loud, but no hit */
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, sent(&b));
    b = beat();
    b.name[2] = '\n';
    TEST_ASSERT_EQUAL(BEAT_LINE_BAD, sent(&b));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_a_beat_comes_back_as_it_was);
    RUN_TEST(test_the_original);
    RUN_TEST(test_garbled_lines_are_refused);
    RUN_TEST(test_unplayable_beats_are_refused);
    return UNITY_END();
}
