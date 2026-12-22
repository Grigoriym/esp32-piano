#include "deck_player.h"

#include <stdio.h>
#include <string.h>

#include "../main/keymap.h"
#include "../main/mixer.h"

#define HEARD    (1 << 17) /* messages kept: minutes, a loop is at most 8 passes */
#define SONG     32768     /* messages in a song */
#define CHANNELS 16
#define NRPNS    16 /* per channel */
/* The toy sends a delay in 100 us units, rounded down: a note on the bar line comes up to this early. */
#define EARLY_US 300

typedef struct {
    int64_t at;
    uint8_t msg[3];
    uint8_t len;
} ev_t;

/* What a channel is set to: its sound, its controls and its NRPNs (filter, reverb...). */
typedef struct {
    int16_t program;
    int16_t cc[120]; /* -1: never sent */
    struct {
        uint8_t msb, lsb, data_lsb, data_msb;
    } nrpn[NRPNS];
    int n_nrpn;
    uint8_t msb, lsb, data_lsb;
    bool is_nrpn; /* the data entries that come are an NRPN's (99/98 came last, not 101/100) */
} chan_t;

typedef struct {
    ev_t ev[SONG]; /* at: from the pass's start */
    int n;
    int64_t len_us, bar_us;
    chan_t chan[CHANNELS];       /* at the pass's start */
    uint8_t held[CHANNELS][128]; /* velocity of the notes sounding across it */
} song_t;

typedef struct {
    song_t song;
    bool has, playing;
    char order; /* waiting for order_at: L P S; 0 none */
    int64_t order_at;
    int64_t order_bar, order_len;
    int64_t start; /* this pass's */
    double scale;  /* 1: at the tempo it was made */
    int pos;
    uint8_t on[CHANNELS][128];
} player_t;

static ev_t heard[HEARD];
static uint32_t n_heard;          /* all of them; the newest HEARD are kept */
static chan_t before[CHANNELS];   /* the channels as they were before the oldest one kept */
static int64_t last_at[CHANNELS]; /* per channel, to keep the order they came in */
static player_t deck[DECKS];

static bool kept_channel(int ch)
{
    for (int l = 0; l < LOOP_CHANNELS; l++) {
        if (ch == LOOP_CH + l || ch == LOOP_ECHO_CH(l)) return true;
    }
    return ch == DRUM_CH;
}

static void chan_init(chan_t c[CHANNELS])
{
    memset(c, 0, sizeof(chan_t) * CHANNELS);
    for (int ch = 0; ch < CHANNELS; ch++) {
        c[ch].program = -1;
        for (int i = 0; i < 120; i++) c[ch].cc[i] = -1;
    }
}

static void chan_data(chan_t *c, uint8_t value)
{
    if (!c->is_nrpn) return;
    int i = 0;
    while (i < c->n_nrpn && (c->nrpn[i].msb != c->msb || c->nrpn[i].lsb != c->lsb)) i++;
    if (i == NRPNS) return;
    if (i == c->n_nrpn) c->n_nrpn++;
    c->nrpn[i].msb = c->msb;
    c->nrpn[i].lsb = c->lsb;
    c->nrpn[i].data_lsb = c->data_lsb;
    c->nrpn[i].data_msb = value;
}

/* A setting that came: remembered. Notes do nothing here. */
static void chan_set(chan_t *c, const uint8_t *m)
{
    if ((m[0] & 0xf0) == 0xc0) c->program = m[1];
    if ((m[0] & 0xf0) != 0xb0) return;
    switch (m[1]) {
        case 99:
            c->msb = m[2];
            c->is_nrpn = true;
            break;
        case 98:
            c->lsb = m[2];
            c->is_nrpn = true;
            break;
        case 101:
        case 100: c->is_nrpn = false; break;
        case 38: c->data_lsb = m[2]; break;
        case 6: chan_data(c, m[2]); break;
        default:
            if (m[1] < 120) c->cc[m[1]] = m[2];
            break;
    }
}

void deck_player_init(void)
{
    n_heard = 0;
    chan_init(before);
    memset(last_at, 0, sizeof(last_at));
    memset(deck, 0, sizeof(deck));
}

void deck_player_heard(int64_t at_us, const uint8_t *msg, int len)
{
    int ch = msg[0] & 0x0f;
    if (msg[0] < 0x80 || msg[0] >= 0xf0 || len < 2 || len > 3 || !kept_channel(ch)) return;
    if ((msg[0] & 0xf0) == 0xb0 && (msg[1] >= 120 || msg[1] == 7))
        return; /* all notes off; the master volume (the synth's) */
    /* An off and an on sent together come out up to 100 us the wrong way round: as they came. */
    if (at_us < last_at[ch] && last_at[ch] - at_us < EARLY_US) at_us = last_at[ch];
    last_at[ch] = at_us;
    ev_t *e = &heard[n_heard % HEARD];
    if (n_heard >= HEARD) chan_set(&before[e->msg[0] & 0x0f], e->msg);
    *e = (ev_t){.at = at_us, .len = (uint8_t)len};
    memcpy(e->msg, msg, (size_t)len);
    n_heard++;
}

static bool is_on(const uint8_t *m)
{
    return (m[0] & 0xf0) == 0x90 && m[2];
}

static bool is_note(const uint8_t *m)
{
    return (m[0] & 0xe0) == 0x80;
}

/* The pass of len_us that ends at end_us, out of what was heard. */
static void take_song(song_t *s, int64_t end_us, int64_t len_us, int64_t bar_us)
{
    int64_t start = end_us - len_us;
    s->n = 0;
    s->len_us = len_us;
    s->bar_us = bar_us;
    memcpy(s->chan, before, sizeof(before));
    memset(s->held, 0, sizeof(s->held));
    uint32_t first = n_heard > HEARD ? n_heard - HEARD : 0;
    for (uint32_t i = first; i < n_heard; i++) {
        const ev_t *e = &heard[i % HEARD];
        int ch = e->msg[0] & 0x0f;
        int64_t t = e->at - start;
        if (t >= len_us - EARLY_US) continue;
        if (t < -EARLY_US) {
            chan_set(&s->chan[ch], e->msg);
            if (is_note(e->msg)) s->held[ch][e->msg[1]] = is_on(e->msg) ? e->msg[2] : 0;
            continue;
        }
        if (s->n == SONG) {
            printf("deck: a song of over %d messages, its end is cut\n", SONG);
            break;
        }
        ev_t x = *e;
        x.at = t < 0 ? 0 : t;
        int j = s->n++; /* in time order, as they came when at the same time */
        for (; j > 0 && s->ev[j - 1].at > x.at; j--) s->ev[j] = s->ev[j - 1];
        s->ev[j] = x;
    }
}

static void send(player_t *p, const uint8_t *m, int len, deck_out_fn out, void *ctx)
{
    if (is_note(m)) p->on[m[0] & 0x0f][m[1]] = is_on(m);
    out(ctx, (int)(p - deck), m, len);
}

static void send3(player_t *p, int status, int a, int b, deck_out_fn out, void *ctx)
{
    uint8_t m[3] = {(uint8_t)status, (uint8_t)a, (uint8_t)b};
    send(p, m, 3, out, ctx);
}

static void notes_off(player_t *p, deck_out_fn out, void *ctx)
{
    for (int ch = 0; ch < CHANNELS; ch++) {
        for (int n = 0; n < 128; n++) {
            if (p->on[ch][n]) send3(p, 0x80 | ch, n, 0, out, ctx);
        }
    }
}

/* The deck's channels as the song wants them. */
static void send_settings(player_t *p, const song_t *s, deck_out_fn out, void *ctx)
{
    for (int ch = 0; ch < CHANNELS; ch++) {
        const chan_t *c = &s->chan[ch];
        if (!kept_channel(ch)) continue;
        send3(p, 0xb0 | ch, 7, 127, out, ctx); /* the master volume is on the whole deck */
        send3(p, 0xb0 | ch, 11, 127, out, ctx);
        send3(p, 0xb0 | ch, MIXER_DRIVE_CC, 0, out, ctx);
        send3(p, 0xb0 | ch, MIXER_PHASER_CC, 0, out, ctx);
        send3(p, 0xb0 | ch, MIXER_WIDE_CC, 0, out, ctx);
        if (c->program >= 0) {
            uint8_t m[2] = {(uint8_t)(0xc0 | ch), (uint8_t)c->program};
            send(p, m, 2, out, ctx);
        }
        for (int i = 0; i < 120; i++) {
            if (c->cc[i] >= 0) send3(p, 0xb0 | ch, i, c->cc[i], out, ctx);
        }
        for (int i = 0; i < c->n_nrpn; i++) { /* whole every time: FluidSynth forgets which after each */
            send3(p, 0xb0 | ch, 99, c->nrpn[i].msb, out, ctx);
            send3(p, 0xb0 | ch, 98, c->nrpn[i].lsb, out, ctx);
            send3(p, 0xb0 | ch, 38, c->nrpn[i].data_lsb, out, ctx);
            send3(p, 0xb0 | ch, 6, c->nrpn[i].data_msb, out, ctx);
        }
    }
}

void deck_player_order(const deck_line_t *d, int64_t at_us)
{
    player_t *p = &deck[d->deck];
    if (d->what != 'L' && !p->has) {
        printf("deck %c: nothing on it\n", 'A' + d->deck);
        return;
    }
    p->order = d->what;
    p->order_at = at_us;
    p->order_bar = d->bar_us;
    p->order_len = d->len_us;
}

static void do_order(player_t *p, deck_out_fn out, void *ctx)
{
    char what = p->order;
    p->order = 0;
    if (p->playing) notes_off(p, out, ctx);
    p->playing = what != 'S';
    if (!p->playing) return;
    const song_t *s = &p->song;
    if (what == 'L') { /* only now: the last of the pass came after the order (sent 150 ms ahead) */
        take_song(&p->song, p->order_at, p->order_len, p->order_bar);
        printf("deck %c: takes %d messages, %.2f s\n", 'A' + (int)(p - deck), s->n, (double)s->len_us / 1e6);
    }
    p->has = true;
    p->start = p->order_at;
    p->scale = p->order_bar > 0 && s->bar_us > 0 ? (double)p->order_bar / (double)s->bar_us : 1;
    p->pos = 0;
    send_settings(p, s, out, ctx);
    for (int ch = 0; ch < CHANNELS; ch++) { /* a pad held over the pass's start: from its middle */
        for (int n = 0; ch != DRUM_CH && n < 128; n++) {
            if (s->held[ch][n]) send3(p, 0x90 | ch, n, s->held[ch][n], out, ctx);
        }
    }
}

/* When p's next message is due: the next one, or the pass's end. */
static int64_t next_note(const player_t *p)
{
    if (!p->playing) return INT64_MAX;
    const song_t *s = &p->song;
    int64_t t = p->pos < s->n ? s->ev[p->pos].at : s->len_us;
    return p->start + (int64_t)((double)t * p->scale + 0.5);
}

void deck_player_run(int64_t now_us, deck_out_fn out, void *ctx)
{
    for (int i = 0; i < DECKS; i++) {
        player_t *p = &deck[i];
        while (true) {
            int64_t note = next_note(p);
            if (p->order && p->order_at <= now_us && p->order_at <= note) {
                do_order(p, out, ctx);
                continue;
            }
            if (note > now_us) break;
            const song_t *s = &p->song;
            if (p->pos < s->n) {
                send(p, s->ev[p->pos].msg, s->ev[p->pos].len, out, ctx);
                p->pos++;
            } else {
                p->start = note;
                p->pos = 0;
            }
        }
    }
}

int64_t deck_player_next(void)
{
    int64_t next = INT64_MAX;
    for (int i = 0; i < DECKS; i++) {
        int64_t note = next_note(&deck[i]);
        if (note < next) next = note;
        if (deck[i].order && deck[i].order_at < next) next = deck[i].order_at;
    }
    return next;
}

void deck_player_reset(deck_out_fn out, void *ctx)
{
    for (int i = 0; i < DECKS; i++) notes_off(&deck[i], out, ctx);
    deck_player_init();
}
