#include "beat_line.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t sum_of(const char *s)
{
    uint8_t sum = 0;
    while (*s) sum += (uint8_t)*s++;
    return sum;
}

void beat_line_write(char out[BEAT_LINE_MAX], size_t style, const rhythm_beat_t *beat)
{
    char *rest = out + 3;
    const size_t room = BEAT_LINE_MAX - 3;
    if (!beat) {
        snprintf(rest, room, "%u -", (unsigned)style);
    } else {
        int n = snprintf(rest, room, "%u %u %u %u ", (unsigned)style, beat->bpm, beat->steps, beat->from);
        const uint32_t *const rows[2] = {beat->hits, beat->loud};
        for (size_t i = 0; i < 2 * (size_t)RHYTHM_DRUMS; i++) {
            n += snprintf(rest + n, room - (size_t)n, "%08lx",
                          (unsigned long)rows[i / RHYTHM_DRUMS][i % RHYTHM_DRUMS]);
        }
        snprintf(rest + n, room - (size_t)n, " %.*s", RHYTHM_NAME - 1, beat->name);
    }
    char sum[4];
    snprintf(sum, sizeof(sum), "%02x ", sum_of(rest));
    memcpy(out, sum, 3);
}

/* Exactly digits hex digits; moves *p past them. */
static bool hex(const char **p, int digits, uint32_t *out)
{
    uint32_t v = 0;
    for (int i = 0; i < digits; i++) {
        char c = **p;
        int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (d < 0) return false;
        v = v << 4 | (uint32_t)d;
        (*p)++;
    }
    *out = v;
    return true;
}

/* A number of 1-3 digits and the space after it. */
static bool number(const char **p, uint32_t *out)
{
    uint32_t v = 0;
    int n = 0;
    while (n < 3 && **p >= '0' && **p <= '9') {
        v = v * 10 + (uint32_t)(**p - '0');
        (*p)++;
        n++;
    }
    if (n == 0 || **p != ' ') return false;
    (*p)++;
    *out = v;
    return true;
}

static bool read_name(const char *p, char name[RHYTHM_NAME])
{
    if (strlen(p) >= RHYTHM_NAME) return false;
    for (const char *c = p; *c; c++) {
        if (*c < ' ' || *c > '~') return false; /* the screen's font is ASCII */
    }
    strncpy(name, p, RHYTHM_NAME);
    return true;
}

static bool playable(const rhythm_beat_t *b)
{
    if (b->steps != 16 && b->steps != 32) return false;
    uint32_t in = b->steps == 32 ? UINT32_MAX : 0xffff;
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) {
        if (b->hits[d] & ~in || b->loud[d] & ~b->hits[d]) return false;
    }
    return b->bpm >= RHYTHM_BPM_MIN && b->bpm <= RHYTHM_BPM_MAX && b->from < RHYTHM_STYLES;
}

beat_line_t beat_line_read(const char *line, size_t *style, rhythm_beat_t *beat)
{
    uint32_t sum;
    uint32_t v[4]; /* style, bpm, steps, from */
    const char *p = line;
    if (!hex(&p, 2, &sum) || *p != ' ') return BEAT_LINE_BAD;
    p++;
    if (sum_of(p) != sum) return BEAT_LINE_BAD;
    if (!number(&p, &v[0]) || v[0] >= RHYTHM_STYLES) return BEAT_LINE_BAD;
    *style = v[0];
    if (strcmp(p, "-") == 0) return BEAT_LINE_ORIGINAL;
    for (int i = 1; i < 4; i++) {
        if (!number(&p, &v[i]) || v[i] > UINT8_MAX) return BEAT_LINE_BAD;
    }
    memset(beat, 0, sizeof(*beat));
    beat->bpm = (uint8_t)v[1];
    beat->steps = (uint8_t)v[2];
    beat->from = (uint8_t)v[3];
    for (size_t i = 0; i < 2 * (size_t)RHYTHM_DRUMS; i++) {
        uint32_t *row = i < RHYTHM_DRUMS ? beat->hits : beat->loud;
        if (!hex(&p, 8, &row[i % RHYTHM_DRUMS])) return BEAT_LINE_BAD;
    }
    if (*p != ' ' || !read_name(p + 1, beat->name) || !playable(beat)) return BEAT_LINE_BAD;
    return BEAT_LINE_BEAT;
}
