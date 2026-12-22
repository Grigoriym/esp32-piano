#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The Hercules' two decks (2026-12-22, the user's idea: song A plays on a deck while song B is made on
 * the piano). Load A / Load B hands the playing loop, its beat included, to a deck: from the next bar
 * line (deck_load) the PC plays it (tools/deck_player.c, from what it heard of the last pass) and the
 * toy's looper is empty for the next song. ▶‖ stops a deck or starts it, on a bar line.
 *
 * This is the toy's side, pure: which deck has a song, which one plays, and the bar lines a playing
 * deck sets for the beat, the metronome and the looper (decks_clock), so a new song fits the one
 * playing. A deck started while something plays takes its tempo. */
#define DECKS 2

/* The deck strips on the PC's synth (tools/chicco_synth.c): CCs on channel 16 of a deck's port, sent by
 * the bridge as the desk's controls move. 0-127; the EQ is flat at 64, the crossfader even at 64. */
#define DECK_CTL_CH    15
#define DECK_CC_VOLUME 20
#define DECK_CC_HIGH   21
#define DECK_CC_MID    22
#define DECK_CC_LOW    23
#define DECK_CC_XFADE  24

/* A clock packet for the bridge once a second while a deck has a song (CC on channel 16): it plays the
 * decks on the toy's clock and must not lose it while the toy is quiet. */
#define DECK_CC_CLOCK 114

/* One of the toy's orders to the PC, a log line on the cable. Times on the toy's clock, us, low 32 bits. */
typedef struct {
    char
        what; /* 'L' load: take the last len_us before at_us and play it from there; 'P' play from the top; 'S' stop */
    int deck; /* 0 A, 1 B */
    uint32_t at_us;
    uint32_t len_us; /* L: a whole number of bars */
    uint32_t bar_us; /* L: the song's bar; P: the bar to play it at */
} deck_line_t;

#define DECK_LINE_MAX 64
void deck_line_write(char line[DECK_LINE_MAX], const deck_line_t *d);
bool deck_line_read(const char *line, deck_line_t *d); /* false: not one, or garbled */

typedef struct {
    bool loaded;
    int64_t from_us; /* plays from here; 0: stopped */
    int64_t stop_us; /* and to here; 0: on and on */
    int64_t bar_us;  /* as it plays */
    int bpm;
    int64_t own_bar_us; /* as it was made */
    int own_bpm;
} deck_slot_t;

typedef struct {
    deck_slot_t slot[DECKS];
    int loading;     /* the deck that takes the loop at load_us, or -1 */
    int64_t load_us; /* a bar line */
} decks_t;

typedef struct {
    int64_t origin_us, bar_us; /* bar_us 0: none */
    int bpm;
} deck_clock_t;

void decks_init(decks_t *d);

/* The bar lines of the deck that plays (also one about to start); false: none does. */
bool decks_clock(const decks_t *d, int64_t now_us, deck_clock_t *out);

/* Asks for the loop (it starts at loop_us, len_us long, in bars of bar_us) on a deck at its first bar line
 * after ahead_us with a whole pass of it heard since changed_us. Call it every scan while d->loading >= 0
 * with the changed_us of then: a loop changed meanwhile waits for another pass. */
void deck_load(decks_t *d, int deck, int64_t loop_us, int64_t len_us, int64_t bar_us, int64_t changed_us,
               int64_t ahead_us);

/* load_us has come: the deck has the song and plays. Fills the order for the PC. */
void deck_loaded(decks_t *d, int64_t len_us, int64_t bar_us, int bpm, deck_line_t *out);

/* ▶‖ on a deck: stops it at the next bar line after ahead_us, or starts it: at the next bar line of the
 * deck playing, else of the toy's own (toy, bar_us 0: nothing runs), else at once. False: nothing to do. */
bool deck_play(decks_t *d, int deck, const deck_clock_t *toy, int64_t ahead_us, deck_line_t *out);

/* What the screen shows of a deck. */
typedef enum { DECK_EMPTY, DECK_LOADING, DECK_STOPPED, DECK_PLAYING } deck_show_t;
deck_show_t deck_show(const decks_t *d, int deck, int64_t now_us);
