#include "deck.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned line_sum(const char *s, size_t n)
{
    unsigned sum = 0;
    for (size_t i = 0; i < n; i++) sum = (sum * 31 + (uint8_t)s[i]) & 0xff;
    return sum;
}

void deck_line_write(char line[DECK_LINE_MAX], const deck_line_t *d)
{
    int n = snprintf(line, DECK_LINE_MAX, "DECK  %c %d %" PRIu32 " %" PRIu32 " %" PRIu32, d->what, d->deck,
                     d->at_us, d->len_us, d->bar_us);
    snprintf(line + n, DECK_LINE_MAX - (size_t)n, " %02x", line_sum(line, (size_t)n));
}

bool deck_line_read(const char *line, deck_line_t *d)
{
    if (strncmp(line, "DECK  ", 6) != 0 || !line[6] || !strchr("LPS", line[6])) return false;
    char *at = NULL;
    unsigned long v[4]; /* deck, at, len, bar */
    const char *from = line + 7;
    for (int i = 0; i < 4; i++) {
        v[i] = strtoul(from, &at, 10);
        from = at;
    }
    if (v[0] >= DECKS) return false;
    *d = (deck_line_t){.what = line[6],
                       .deck = (int)v[0],
                       .at_us = (uint32_t)v[1],
                       .len_us = (uint32_t)v[2],
                       .bar_us = (uint32_t)v[3]};
    /* Written again: the same text means every character was right, the sum included. */
    char again[DECK_LINE_MAX];
    deck_line_write(again, d);
    return strcmp(again, line) == 0;
}

void decks_init(decks_t *d)
{
    memset(d, 0, sizeof(*d));
    d->loading = -1;
}

/* The first line of a grid at or after t. */
static int64_t line_after(int64_t origin, int64_t bar, int64_t t)
{
    int64_t since = t - origin;
    int64_t n = since / bar + (since % bar > 0);
    return origin + n * bar;
}

static bool plays(const deck_slot_t *s, int64_t now_us)
{
    return s->from_us && (!s->stop_us || now_us < s->stop_us);
}

bool decks_clock(const decks_t *d, int64_t now_us, deck_clock_t *out)
{
    for (int i = 0; i < DECKS; i++) {
        const deck_slot_t *s = &d->slot[i];
        if (!plays(s, now_us)) continue;
        /* Some bars before it starts: the metronome clicks on up to a start still to come. */
        *out = (deck_clock_t){.origin_us = s->from_us - 4 * s->bar_us, .bar_us = s->bar_us, .bpm = s->bpm};
        return true;
    }
    return false;
}

void deck_load(decks_t *d, int deck, int64_t loop_us, int64_t len_us, int64_t bar_us, int64_t changed_us,
               int64_t ahead_us)
{
    int64_t from = changed_us + len_us > ahead_us ? changed_us + len_us : ahead_us;
    if (d->loading == deck && d->load_us >= changed_us + len_us)
        return; /* the line asked for is still right */
    d->loading = deck;
    d->load_us = line_after(loop_us, bar_us, from);
}

void deck_loaded(decks_t *d, int64_t len_us, int64_t bar_us, int bpm, deck_line_t *out)
{
    d->slot[d->loading] = (deck_slot_t){.loaded = true,
                                        .from_us = d->load_us,
                                        .bar_us = bar_us,
                                        .bpm = bpm,
                                        .own_bar_us = bar_us,
                                        .own_bpm = bpm};
    *out = (deck_line_t){.what = 'L',
                         .deck = d->loading,
                         .at_us = (uint32_t)d->load_us,
                         .len_us = (uint32_t)len_us,
                         .bar_us = (uint32_t)bar_us};
    d->loading = -1;
}

bool deck_play(decks_t *d, int deck, const deck_clock_t *toy, int64_t ahead_us, deck_line_t *out)
{
    deck_slot_t *s = &d->slot[deck];
    if (!s->loaded || d->loading == deck) return false;
    if (plays(s, ahead_us)) {
        if (s->stop_us) return false; /* stops already */
        s->stop_us = line_after(s->from_us, s->bar_us, ahead_us);
        *out = (deck_line_t){.what = 'S', .deck = deck, .at_us = (uint32_t)s->stop_us};
        return true;
    }
    deck_clock_t c = {.origin_us = ahead_us, .bar_us = s->own_bar_us, .bpm = s->own_bpm};
    if (!decks_clock(d, ahead_us, &c) && toy->bar_us) c = *toy;
    s->from_us = line_after(c.origin_us, c.bar_us, ahead_us);
    s->stop_us = 0;
    s->bar_us = c.bar_us;
    s->bpm = c.bpm;
    *out = (deck_line_t){
        .what = 'P', .deck = deck, .at_us = (uint32_t)s->from_us, .bar_us = (uint32_t)s->bar_us};
    return true;
}

deck_show_t deck_show(const decks_t *d, int deck, int64_t now_us)
{
    const deck_slot_t *s = &d->slot[deck];
    if (d->loading == deck) return DECK_LOADING;
    if (!s->loaded) return DECK_EMPTY;
    return plays(s, now_us) ? DECK_PLAYING : DECK_STOPPED;
}
