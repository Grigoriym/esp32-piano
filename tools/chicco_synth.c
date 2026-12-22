/*
 * The PC's synth: FluidSynth's library with the Drive knob applied to each layer by itself
 * (2026-12-19, the user: Drive on the whole mix was the one knob that wasn't per layer).
 *
 *   chicco_synth [-g gain] [-l level] font.sf2...                     live: ALSA in, PipeWire out
 *   chicco_synth [-g gain] [-l level] -F out.wav song.mid font.sf2... renders a file (tools/render_riffs.py)
 *
 * Why not the fluidsynth program: it only gives the finished mix. The library renders every MIDI
 * channel apart (dry and reverb), so here each part (bus) is summed, driven, then mixed: the live
 * keys with their chicks' channels, DEMO, each loop layer with its echoes. The drums and the
 * metronome stay clean. Drive is CC MIXER_DRIVE_CC on the part's own channel: 0 leaves the sound
 * untouched, 127 is a hard tanh. Phaser (2026-12-20) is CC MIXER_PHASER_CC the same way, after Drive.
 *
 * Drive works on the sound as if the part's volume (CC7) and fader (CC11) were full, and they act
 * after it: a tanh evens out levels, so a driven layer would hardly follow its fader or Pump.
 *
 * Wide (2026-12-22) is CC MIXER_WIDE_CC on the part's channel: every note on it plays on two more channels too,
 * the part's copies, detuned either way. They are past the ones MIDI reaches and follow all the part's settings.
 *
 * The two decks (2026-12-22, main/deck.h) are 32 more channels, on ALSA ports 1 and 2: each has its own
 * layers and drums, summed into a strip with the desk's three EQ knobs, volume fader and crossfader. The
 * master volume (CC7 on the keys' channel) is on the strip: the songs' own CC7 is full.
 *
 * Ubuntu's package has the library without its headers (libfluidsynth-dev isn't installed), so the
 * few functions used are declared here, as in FluidSynth 2.3's API.
 */
#include <math.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../main/deck.h"
#include "../main/fx.h"
#include "../main/keymap.h"
#include "../main/mixer.h"

typedef struct fluid_settings fluid_settings_t;
typedef struct fluid_synth fluid_synth_t;
typedef struct fluid_player fluid_player_t;
typedef struct fluid_event fluid_midi_event_t;
typedef struct fluid_driver fluid_driver_t;
typedef int (*midi_fn)(void *data, fluid_midi_event_t *e);
typedef int (*audio_fn)(void *data, int len, int nfx, float *fx[], int nout, float *out[]);
fluid_settings_t *new_fluid_settings(void);
int fluid_settings_setint(fluid_settings_t *s, const char *name, int v);
int fluid_settings_setnum(fluid_settings_t *s, const char *name, double v);
int fluid_settings_setstr(fluid_settings_t *s, const char *name, const char *v);
fluid_synth_t *new_fluid_synth(fluid_settings_t *s);
int fluid_synth_sfload(fluid_synth_t *s, const char *file, int reset);
int fluid_synth_set_channel_type(fluid_synth_t *s, int chan, int type);
int fluid_synth_set_portamento_mode(fluid_synth_t *s, int chan, int mode);
int fluid_synth_handle_midi_event(void *synth, fluid_midi_event_t *e);
int fluid_synth_process(fluid_synth_t *s, int len, int nfx, float *fx[], int nout, float *out[]);
int fluid_midi_event_get_type(const fluid_midi_event_t *e);
int fluid_midi_event_get_channel(const fluid_midi_event_t *e);
int fluid_midi_event_get_control(const fluid_midi_event_t *e);
int fluid_midi_event_get_value(const fluid_midi_event_t *e);
int fluid_midi_event_get_key(const fluid_midi_event_t *e);
int fluid_midi_event_get_velocity(const fluid_midi_event_t *e);
int fluid_midi_event_get_program(const fluid_midi_event_t *e);
int fluid_midi_event_get_pitch(const fluid_midi_event_t *e);
int fluid_synth_noteon(fluid_synth_t *s, int chan, int key, int vel);
int fluid_synth_noteoff(fluid_synth_t *s, int chan, int key);
int fluid_synth_cc(fluid_synth_t *s, int chan, int ctrl, int val);
int fluid_synth_program_change(fluid_synth_t *s, int chan, int program);
int fluid_synth_pitch_bend(fluid_synth_t *s, int chan, int val);
int fluid_synth_set_gen(fluid_synth_t *s, int chan, int param, float value);
fluid_driver_t *new_fluid_audio_driver2(fluid_settings_t *s, audio_fn f, void *data);
fluid_driver_t *new_fluid_midi_driver(fluid_settings_t *s, midi_fn f, void *data);
fluid_player_t *new_fluid_player(fluid_synth_t *s);
int fluid_player_set_playback_callback(fluid_player_t *p, midi_fn f, void *data);
int fluid_player_add(fluid_player_t *p, const char *file);
int fluid_player_play(fluid_player_t *p);
int fluid_player_get_status(fluid_player_t *p);
void pw_init(int *argc, char ***argv);

#define PORT_CHANNELS   16
#define CHANNELS        (PORT_CHANNELS * (1 + DECKS)) /* live: the toy's, then a deck's each; a file: the toy's */
#define WIDE_PARTS      (1 + LOOP_CHANNELS + DECKS * LOOP_CHANNELS) /* the keys, the layers, the decks' layers */
#define WIDE_CENTS      12.0f
#define GEN_FINE_TUNE   52
#define ALL_CHANNELS    ((CHANNELS + 2 * WIDE_PARTS + 15) / 16 * 16) /* FluidSynth takes them in 16s */
#define BLOCK           64                                           /* FluidSynth's own block */
#define RATE            44100
#define FX_BUFS         4     /* per channel: reverb left, right, chorus left, right */
#define DRIVE_GAIN      24.0f /* the tanh's input gain at the top: 1 + this */
#define DRIVE_WET       0.5f  /* the driven sound's level at the top: tanh's output sits near full scale */
#define PHASER_STAGES   6     /* all-pass filters in a row: three notches */
#define PHASER_HZ       0.27f /* the sweep: there and back in ~3.7 s, two bars at 130 bpm */
#define PHASER_LOW      250.0f
#define PHASER_HIGH     3500.0f
#define PHASER_WET      0.5f /* at the top: as much swept as dry sound, the deepest notches */
#define PHASER_FEEDBACK 0.55f
#define PHASER_MAKEUP   0.2f /* louder by this much at the top: the notches cost ~2 dB */
#define PI              3.14159265f
#define LEVEL_MIN       0.01f /* a part quieter than this is driven as if it were this loud */

typedef enum { BUS_CLEAN, BUS_LIVE, BUS_DEMO, BUS_LAYER, BUS_DECK = BUS_LAYER + LOOP_CHANNELS } bus_t;
#define DECK_BUSES (1 + LOOP_CHANNELS) /* its drums (clean), its layers */
#define BUSES      (BUS_DECK + DECKS * DECK_BUSES)

#define EQ_LOW_HZ  250.0f /* the Bass knob is below it, Treble above EQ_HIGH_HZ, Medium between */
#define EQ_HIGH_HZ 2500.0f

typedef struct {
    float b0, b1, b2, a1, a2;
} biquad_t;

/* One side of a deck's EQ: Linkwitz-Riley crossovers (each filter twice), the low band through the upper
 * crossover too, so the three bands add up flat and a knob at 0 takes its band out completely. */
typedef struct {
    float low[2][2], rest[2][2], mid[2][2], high[2][2], low_lp[2][2], low_hp[2][2];
} eq_t;

typedef struct {
    eq_t eq[2];
    float now[3]; /* the gain of each band as the last block ended, volume and crossfader in it */
} strip_t;

typedef struct {
    float gain, dry, wet, level;
} drive_t;

typedef struct {
    float amount; /* 0-1, as the last block ended */
    float a[2];   /* each side's all-pass coefficient, as the last block ended */
    float last[2];
    float z[2][PHASER_STAGES];
} phaser_t;

static fluid_synth_t *synth;
static _Atomic uint8_t cc_drive[CHANNELS], cc_phaser[CHANNELS], cc_volume[CHANNELS], cc_fader[CHANNELS];
static int bus_of[ALL_CHANNELS]; /* each channel's part */
static int copy_of[CHANNELS];    /* a part's keys: its first Wide copy, the second is the next one; 0 none */
static bool wide[CHANNELS];
static _Atomic bool in_use[ALL_CHANNELS]; /* heard at all: a copy only once its part was wide */
static int lead_of[BUSES];                /* the channel whose CCs count for the part */
static drive_t drive_now[BUSES];
static phaser_t phaser_now[BUSES];
static strip_t strips[DECKS];
static _Atomic uint8_t ctl[DECKS][3], ctl_volume[DECKS], ctl_xfade; /* the desk */
static biquad_t lp_low, hp_low, lp_high, hp_high;
static int channels = PORT_CHANNELS; /* that MIDI reaches */
static int all_channels;             /* with the Wide copies */
static float phaser_lfo;             /* 0-1, one sweep for every part */
static float out_level = 1;
static volatile sig_atomic_t quit;
static bool to_file; /* rendering: no log */

static void map_buses(void)
{
    static const int LIVE[] = {KEY_CH, FX_ECHO_CH};
    for (size_t i = 0; i < sizeof(LIVE) / sizeof(LIVE[0]); i++) bus_of[LIVE[i]] = BUS_LIVE;
    lead_of[BUS_LIVE] = KEY_CH;
    bus_of[1] = BUS_DEMO;
    lead_of[BUS_DEMO] = 1;
    for (int l = 0; l < LOOP_CHANNELS; l++) {
        bus_of[LOOP_CH + l] = bus_of[LOOP_ECHO_CH(l)] = BUS_LAYER + l;
        lead_of[BUS_LAYER + l] = LOOP_CH + l;
    }
    for (int d = 0; d < DECKS; d++) {
        int ch0 = PORT_CHANNELS * (1 + d);
        int bus0 = BUS_DECK + d * DECK_BUSES;
        for (int ch = 0; ch < PORT_CHANNELS; ch++) bus_of[ch0 + ch] = bus0;
        lead_of[bus0] = ch0 + DRUM_CH;
        for (int l = 0; l < LOOP_CHANNELS; l++) {
            bus_of[ch0 + LOOP_CH + l] = bus_of[ch0 + LOOP_ECHO_CH(l)] = bus0 + 1 + l;
            lead_of[bus0 + 1 + l] = ch0 + LOOP_CH + l;
        }
    }
}

/* Two channels past the MIDI ones for each part's Wide. */
static void map_copies(void)
{
    int next = channels;
    for (int ch = 0; ch < channels; ch++) {
        in_use[ch] = true;
        int in_port = ch % PORT_CHANNELS;
        if (ch != KEY_CH && (in_port < LOOP_CH || in_port >= LOOP_CH + LOOP_CHANNELS)) continue;
        copy_of[ch] = next;
        bus_of[next] = bus_of[next + 1] = bus_of[ch];
        next += 2;
    }
    all_channels = (next + 15) / 16 * 16;
}

/* No drive, no phaser: the metronome and the drums, a deck's too. */
static bool clean(int bus)
{
    return bus == BUS_CLEAN || (bus >= BUS_DECK && (bus - BUS_DECK) % DECK_BUSES == 0);
}

/* Butterworth, second order (RBJ's cookbook). */
static biquad_t butterworth(float hz, bool high)
{
    float w = 2 * PI * hz / RATE;
    float alpha = sinf(w) / sqrtf(2);
    float c = cosf(w);
    float a0 = 1 + alpha;
    float b1 = high ? -(1 + c) : 1 - c;
    return (biquad_t){.b0 = fabsf(b1) / 2 / a0,
                      .b1 = b1 / a0,
                      .b2 = fabsf(b1) / 2 / a0,
                      .a1 = -2 * c / a0,
                      .a2 = (1 - alpha) / a0};
}

static float filter_twice(const biquad_t *q, float z[2][2], float x)
{
    for (int i = 0; i < 2; i++) {
        float y = q->b0 * x + z[i][0];
        z[i][0] = q->b1 * x - q->a1 * y + z[i][1];
        z[i][1] = q->b2 * x - q->a2 * y;
        x = y;
    }
    return x;
}

/* An EQ knob: silence at 0, flat at 64, twice as loud (+6 dB) at 127. */
static float eq_gain(uint8_t v)
{
    float x = v <= 64 ? (float)v / 64 : 1 + (float)(v - 64) / 63;
    return v <= 64 ? x * x : x;
}

/* A deck's part of the crossfader: full up to the middle, then down to nothing at the other's end. */
static float xfade_gain(int d, uint8_t x)
{
    float mine = (float)(d == 0 ? 127 - x : x) / 63;
    return mine > 1 ? 1 : mine;
}

/* A deck's sound through its strip, added to left and right. */
static void strip_block(int d, float *const in[2], float *const out[2], int len)
{
    strip_t *s = &strips[d];
    float volume = ctl_volume[d] / 127.0f;
    float master = cc_volume[KEY_CH] / 127.0f;
    float all = volume * volume * master * master * xfade_gain(d, ctl_xfade);
    float to[3];
    for (int b = 0; b < 3; b++) to[b] = all * eq_gain(ctl[d][b]);
    for (int side = 0; side < 2; side++) {
        eq_t *q = &s->eq[side];
        for (int i = 0; i < len; i++) {
            float x = in[side][i] + 1e-20f; /* no denormals in a silent deck */
            float low = filter_twice(&lp_low, q->low, x);
            float rest = filter_twice(&hp_low, q->rest, x);
            float band[3] = {filter_twice(&lp_high, q->low_lp, low) + filter_twice(&hp_high, q->low_hp, low),
                             filter_twice(&lp_high, q->mid, rest), filter_twice(&hp_high, q->high, rest)};
            float t = (float)(i + 1) / (float)len;
            for (int b = 0; b < 3; b++) out[side][i] += band[b] * (s->now[b] + (to[b] - s->now[b]) * t);
        }
    }
    memcpy(s->now, to, sizeof(to));
}

/* What a part's Drive, volume and fader ask for now. FluidSynth's CC7 and CC11 are both (v/127)^2. */
static drive_t drive_want(int bus)
{
    int ch = lead_of[bus];
    float d = cc_drive[ch] / 127.0f;
    float v = cc_volume[ch] / 127.0f;
    float f = cc_fader[ch] / 127.0f;
    float level = v * v * f * f;
    return (drive_t){.gain = 1 + DRIVE_GAIN * powf(d, 1.5f),
                     .dry = 1 - d,
                     .wet = DRIVE_WET * d,
                     .level = level < LEVEL_MIN ? LEVEL_MIN : level};
}

/* Drives one part in place, gliding from the last block's setting to this one's: no clicks. */
static void drive_block(int bus, float *left, float *right, int len)
{
    drive_t to = drive_want(bus);
    drive_t at = drive_now[bus];
    drive_now[bus] = to;
    if (at.wet == 0 && to.wet == 0) return; /* bit for bit the synth's own sound */
    for (int i = 0; i < len; i++) {
        float t = (float)(i + 1) / (float)len;
        float gain = at.gain + (to.gain - at.gain) * t;
        float dry = at.dry + (to.dry - at.dry) * t;
        float wet = at.wet + (to.wet - at.wet) * t;
        float level = at.level + (to.level - at.level) * t;
        left[i] = dry * left[i] + wet * level * tanhf(gain * left[i] / level);
        right[i] = dry * right[i] + wet * level * tanhf(gain * right[i] / level);
    }
}

/* The all-pass coefficient where a side's sweep is now; the right side a quarter sweep behind the left. */
static float phaser_coef(int side)
{
    float x = 0.5f - 0.5f * cosf(2 * PI * (phaser_lfo + 0.25f * (float)side));
    float t = tanf(PI * PHASER_LOW * powf(PHASER_HIGH / PHASER_LOW, x) / RATE);
    return (t - 1) / (t + 1);
}

/* Phases one part in place: the sound plus itself through the all-passes, gliding like drive_block. */
static void phaser_block(int bus, float *sides[2], int len)
{
    phaser_t *p = &phaser_now[bus];
    float from = p->amount;
    float to = cc_phaser[lead_of[bus]] / 127.0f;
    if (from == 0 && to == 0) return; /* bit for bit the sound without it */
    if (from == 0) *p = (phaser_t){.a = {phaser_coef(0), phaser_coef(1)}};
    p->amount = to;
    for (int side = 0; side < 2; side++) {
        float a0 = p->a[side];
        float a1 = phaser_coef(side);
        float last = p->last[side];
        float *z = p->z[side];
        for (int i = 0; i < len; i++) {
            float t = (float)(i + 1) / (float)len;
            float a = a0 + (a1 - a0) * t;
            float amount = from + (to - from) * t;
            float wet = PHASER_WET * amount;
            float y =
                sides[side][i] + PHASER_FEEDBACK * amount * last + 1e-20f; /* no denormals in a fading tail */
            for (int s = 0; s < PHASER_STAGES; s++) {
                float out = a * y + z[s];
                z[s] = y - a * out;
                y = out;
            }
            last = y;
            sides[side][i] = (1 + PHASER_MAKEUP * amount) * ((1 - wet) * sides[side][i] + wet * y);
        }
        p->a[side] = a1;
        p->last[side] = last;
    }
}

/* One block (at most BLOCK frames), added up into left and right. */
static void render_block(float *left, float *right, int len)
{
    static float dry_buf[ALL_CHANNELS * 2][BLOCK], fx_buf[ALL_CHANNELS * FX_BUFS][BLOCK];
    static float bus_buf[BUSES][2][BLOCK];
    float *dry[ALL_CHANNELS * 2];
    float *fx[ALL_CHANNELS * FX_BUFS];
    for (int i = 0; i < ALL_CHANNELS * 2; i++) dry[i] = dry_buf[i];
    for (int i = 0; i < ALL_CHANNELS * FX_BUFS; i++) fx[i] = fx_buf[i];
    memset(dry_buf, 0, sizeof(dry_buf)); /* fluid_synth_process adds to what is there */
    memset(fx_buf, 0, sizeof(fx_buf));
    memset(bus_buf, 0, sizeof(bus_buf));
    fluid_synth_process(synth, len, all_channels * FX_BUFS, fx, all_channels * 2, dry);
    for (int ch = 0; ch < all_channels; ch++) {
        if (!in_use[ch]) continue; /* so nothing changes until Wide is used */
        for (int side = 0; side < 2; side++) {
            float *b = bus_buf[bus_of[ch]][side];
            const float *d = dry_buf[ch * 2 + side];
            const float *reverb = fx_buf[ch * FX_BUFS + side];
            const float *chorus = fx_buf[ch * FX_BUFS + 2 + side];
            for (int i = 0; i < len; i++) b[i] += d[i] + reverb[i] + chorus[i];
        }
    }
    memset(left, 0, (size_t)len * sizeof(float));
    memset(right, 0, (size_t)len * sizeof(float));
    for (int b = 0; b < (channels == CHANNELS ? BUSES : BUS_DECK); b++) {
        if (!clean(b)) {
            drive_block(b, bus_buf[b][0], bus_buf[b][1], len);
            phaser_block(b, (float *[2]){bus_buf[b][0], bus_buf[b][1]}, len);
        }
        if (b >= BUS_DECK) { /* a deck's parts, added up in its first */
            float (*deck)[BLOCK] = bus_buf[b - (b - BUS_DECK) % DECK_BUSES];
            if (!clean(b)) {
                for (int side = 0; side < 2; side++) {
                    for (int i = 0; i < len; i++) deck[side][i] += bus_buf[b][side][i];
                }
            }
            if ((b - BUS_DECK) % DECK_BUSES == DECK_BUSES - 1)
                strip_block((b - BUS_DECK) / DECK_BUSES, (float *const[2]){deck[0], deck[1]},
                            (float *const[2]){left, right}, len);
            continue;
        }
        for (int i = 0; i < len; i++) {
            left[i] += out_level * bus_buf[b][0][i];
            right[i] += out_level * bus_buf[b][1][i];
        }
    }
    phaser_lfo += PHASER_HZ * (float)len / RATE;
    if (phaser_lfo >= 1) phaser_lfo -= 1;
}

static int on_audio(void *data, int len, int nfx, float *fx[], int nout, float *out[])
{
    (void)data;
    (void)nfx;
    (void)fx;
    if (nout < 2) return -1;
    for (int at = 0; at < len; at += BLOCK)
        render_block(out[0] + at, out[1] + at, len - at < BLOCK ? len - at : BLOCK);
    return 0;
}

/* One of the desk's controls on a deck's channel 16. */
static void on_desk(int d, int cc, uint8_t v)
{
    switch (cc) {
        case DECK_CC_VOLUME: ctl_volume[d] = v; break;
        case DECK_CC_LOW: ctl[d][0] = v; break;
        case DECK_CC_MID: ctl[d][1] = v; break;
        case DECK_CC_HIGH: ctl[d][2] = v; break;
        case DECK_CC_XFADE: ctl_xfade = v; break;
        default: break;
    }
}

/* What a part's channel gets, its two Wide copies get too; notes only while it is on. */
static void to_copies(int ch, const fluid_midi_event_t *e)
{
    for (int c = copy_of[ch]; c < copy_of[ch] + 2; c++) {
        switch (fluid_midi_event_get_type(e)) {
            case 0x90:
                if (fluid_midi_event_get_velocity(e) == 0)
                    fluid_synth_noteoff(synth, c, fluid_midi_event_get_key(e));
                else if (wide[ch])
                    fluid_synth_noteon(synth, c, fluid_midi_event_get_key(e),
                                       fluid_midi_event_get_velocity(e));
                break;
            case 0x80: fluid_synth_noteoff(synth, c, fluid_midi_event_get_key(e)); break;
            case 0xb0:
                fluid_synth_cc(synth, c, fluid_midi_event_get_control(e), fluid_midi_event_get_value(e));
                break;
            case 0xc0: fluid_synth_program_change(synth, c, fluid_midi_event_get_program(e)); break;
            case 0xe0: fluid_synth_pitch_bend(synth, c, fluid_midi_event_get_pitch(e)); break;
            default: break;
        }
    }
}

/* Wide's switch; off ends the copies still sounding. */
static void set_wide(int ch, bool on)
{
    if (wide[ch] && !on) {
        for (int c = copy_of[ch]; c < copy_of[ch] + 2; c++) fluid_synth_cc(synth, c, 123, 0);
    }
    wide[ch] = on;
    if (on) in_use[copy_of[ch]] = in_use[copy_of[ch] + 1] = true;
}

static int on_midi(void *data, fluid_midi_event_t *e)
{
    (void)data;
    int ch = fluid_midi_event_get_channel(e);
    if (fluid_midi_event_get_type(e) == 0xb0 && ch >= 0 && ch < CHANNELS) {
        uint8_t v = (uint8_t)fluid_midi_event_get_value(e);
        if (ch >= PORT_CHANNELS && ch % PORT_CHANNELS == DECK_CTL_CH) {
            on_desk(ch / PORT_CHANNELS - 1, fluid_midi_event_get_control(e), v);
            return 0;
        }
        switch (fluid_midi_event_get_control(e)) {
            case 7: cc_volume[ch] = v; break;
            case 11: cc_fader[ch] = v; break;
            case MIXER_DRIVE_CC:
                if (!to_file && cc_drive[ch] != v && ch < PORT_CHANNELS && lead_of[bus_of[ch]] == ch
                    && !clean(bus_of[ch]))
                    printf("drive %d on channel %d\n", v, ch + 1);
                cc_drive[ch] = v;
                return 0;
            case MIXER_PHASER_CC: cc_phaser[ch] = v; return 0;
            case MIXER_WIDE_CC:
                if (copy_of[ch]) set_wide(ch, v > 0);
                return 0;
            default: break;
        }
    }
    if (ch >= 0 && ch < CHANNELS && copy_of[ch]) to_copies(ch, e);
    return fluid_synth_handle_midi_event(synth, e);
}

static void put_le(uint8_t *p, uint32_t v, int bytes)
{
    for (int i = 0; i < bytes; i++) p[i] = (uint8_t)(v >> (8 * i));
}

static int16_t to_s16(float x)
{
    float v = x * 32767.0f;
    return (int16_t)lrintf(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

/* Plays song to the end into a 16-bit stereo WAV, plus a second for the tails. */
static int render_file(const char *song, const char *path)
{
    fluid_player_t *player = new_fluid_player(synth);
    if (!player || fluid_player_set_playback_callback(player, on_midi, NULL) != 0
        || fluid_player_add(player, song) != 0 || fluid_player_play(player) != 0)
        return 1;
    FILE *f = fopen(path, "wb");
    if (!f) return 1;
    uint8_t head[44] = "RIFF....WAVEfmt ";
    uint32_t frames = 0;
    fwrite(head, 1, sizeof(head), f);
    int tail = RATE / BLOCK;
    while (fluid_player_get_status(player) == 1 || tail-- > 0) { /* 1: FLUID_PLAYER_PLAYING */
        float left[BLOCK];
        float right[BLOCK];
        uint8_t pcm[BLOCK * 4];
        render_block(left, right, BLOCK);
        for (int i = 0; i < BLOCK; i++) {
            put_le(pcm + (size_t)i * 4, (uint16_t)to_s16(left[i]), 2);
            put_le(pcm + (size_t)i * 4 + 2, (uint16_t)to_s16(right[i]), 2);
        }
        fwrite(pcm, 1, sizeof(pcm), f);
        frames += BLOCK;
    }
    put_le(head + 4, 36 + frames * 4, 4);
    put_le(head + 16, 16, 4);
    put_le(head + 20, 1, 2); /* PCM */
    put_le(head + 22, 2, 2);
    put_le(head + 24, RATE, 4);
    put_le(head + 28, RATE * 4, 4);
    put_le(head + 32, 4, 2);
    put_le(head + 34, 16, 2);
    memcpy(head + 36, "data", 4);
    put_le(head + 40, frames * 4, 4);
    rewind(f);
    fwrite(head, 1, sizeof(head), f);
    return fclose(f) == 0 ? 0 : 1;
}

static void on_signal(int sig)
{
    (void)sig;
    quit = 1;
}

static fluid_settings_t *settings(double gain)
{
    fluid_settings_t *s = new_fluid_settings();
    fluid_settings_setnum(s, "synth.gain", gain);
    fluid_settings_setnum(s, "synth.sample-rate", RATE);
    fluid_settings_setint(s, "synth.polyphony",
                          512); /* the default 256: five wide parts of chords took 346 */
    fluid_settings_setint(s, "synth.midi-channels", all_channels); /* the ALSA client has a port per 16 */
    fluid_settings_setint(s, "synth.audio-channels", all_channels);
    fluid_settings_setint(s, "synth.audio-groups", all_channels);
    fluid_settings_setint(s, "synth.effects-groups", all_channels);
    /* Reverb: a huge space (2026-11-06, the user's pick C of an audition); the default room is too small to hear. */
    fluid_settings_setnum(s, "synth.reverb.room-size", 1.0);
    fluid_settings_setnum(s, "synth.reverb.damp", 0.0);
    fluid_settings_setnum(s, "synth.reverb.level", 1.0);
    fluid_settings_setnum(s, "synth.reverb.width", 1.0);
    /* 256 (~5 ms): PipeWire runs the whole graph at the smallest quantum any client asks for, and 64
     * made all desktop audio crackle. */
    fluid_settings_setstr(s, "audio.driver", "pipewire");
    fluid_settings_setint(s, "audio.period-size", 256);
    fluid_settings_setint(s, "audio.periods", 2);
    fluid_settings_setstr(s, "midi.driver", "alsa_seq");
    fluid_settings_setint(s, "midi.autoconnect", 0);
    return s;
}

int main(int argc, char **argv)
{
    double gain = 0.4;
    const char *wav = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "g:l:F:")) != -1) {
        if (opt == 'g') gain = atof(optarg);
        else if (opt == 'l') out_level = (float)atof(optarg);
        else if (opt == 'F') wav = optarg;
        else return 2;
    }
    const char *song = wav && optind < argc ? argv[optind++] : NULL;
    if (optind >= argc) {
        fprintf(stderr, "usage: chicco_synth [-g gain] [-l level] [-F out.wav song.mid] font.sf2...\n");
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    map_buses();
    for (int ch = 0; ch < CHANNELS; ch++) {
        cc_volume[ch] = 100; /* FluidSynth's own start values */
        cc_fader[ch] = 127;
    }
    for (int b = 0; b < BUSES; b++) drive_now[b] = drive_want(b);
    lp_low = butterworth(EQ_LOW_HZ, false);
    hp_low = butterworth(EQ_LOW_HZ, true);
    lp_high = butterworth(EQ_HIGH_HZ, false);
    hp_high = butterworth(EQ_HIGH_HZ, true);
    ctl_xfade = 64;
    for (int d = 0; d < DECKS; d++) { /* until the desk's controls move: up and flat */
        ctl_volume[d] = 127;
        for (int b = 0; b < 3; b++) ctl[d][b] = 64;
    }
    to_file = wav != NULL;
    if (!to_file) channels = CHANNELS;
    map_copies();
    fluid_settings_t *s = settings(gain);
    if (wav) fluid_settings_setstr(s, "player.timing-source", "sample");
    synth = new_fluid_synth(s);
    if (!synth) return 1;
    for (int ch = PORT_CHANNELS + DRUM_CH; ch < channels;
         ch += PORT_CHANNELS) /* 1: a drum channel, as 10 is */
        fluid_synth_set_channel_type(synth, ch, 1);
    for (int i = optind; i < argc; i++) {
        if (fluid_synth_sfload(synth, argv[i], 1) < 0) {
            fprintf(stderr, "chicco_synth: can't load %s\n", argv[i]);
            return 1;
        }
    }
    /* Glide: portamento on every note, not only overlapping ones (the library's default). */
    for (int ch = 0; ch < all_channels; ch++) fluid_synth_set_portamento_mode(synth, ch, 0);
    for (int ch = 0; ch < channels; ch++) {
        if (!copy_of[ch]) continue;
        fluid_synth_set_gen(synth, copy_of[ch], GEN_FINE_TUNE, WIDE_CENTS);
        fluid_synth_set_gen(synth, copy_of[ch] + 1, GEN_FINE_TUNE, -WIDE_CENTS);
    }
    if (wav) return render_file(song, wav);

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    pw_init(NULL, NULL);
    if (!new_fluid_audio_driver2(s, on_audio, NULL) || !new_fluid_midi_driver(s, on_midi, NULL)) {
        fprintf(stderr, "chicco_synth: no audio or MIDI driver\n");
        return 1;
    }
    while (!quit) pause();
    return 0; /* the drivers end with the process */
}
