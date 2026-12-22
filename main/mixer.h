/*
 * The pots: a small mixer and two effects. Pure (no ESP-IDF), host-tested.
 *
 * Pot 1 sets the beat's loudness: it scales its note-on velocities (0-127, 127 =
 * as played). Pot 3 is the live keys' fader: CC11 (expression) on the keys'
 * channel, so a held note follows it too (2026-11-06, the user's ask; it also
 * works on ROCK's growl, which ignores velocity). Pot 2 is Drive, pot 6 the Phaser.
 * VOLUME +/- stays the master volume on top.
 *
 * Pot 4 is a filter (127 open, 0 dark), pot 5 the reverb (0 dry), on the live
 * keys and DEMO. A loop layer keeps pot 3's fader, the filter and the reverb it was recorded with
 * (frozen onto its channel when it's added; the user: "we shouldn't touch the
 * recordings", 2026-11-06). The drums stay as they are.
 *
 * Pots 7-10 (2026-11-09) are effects on the live keys and DEMO like the filter
 * and reverb, frozen onto a loop layer the same way: pluck (2026-11-10, was a resonance: each note starts at the
 * filter pot's cutoff and closes by up to MIXER_PLUCK_CENTS in ~200 ms; gen 8 lowered by the depth, modEnvToFilterFc
 * opening it back, the filter envelope's shape on gens 25-29; rendered on the saw lead at 4800 cents: ~2400 Hz to
 * ~300 Hz within 350 ms; the electric piano, dark already, barely changes), release
 * (releaseVolEnv, -/+MIXER_RELEASE_TC with the preset's own in the middle; rendered on the saw lead:
 * 60 ms to 1.9 s), tremolo (modLfoToVolume, 0 to MIXER_TREMOLO_STEPS cB at FluidSynth's default ~8 Hz LFO;
 * rendered on the saw lead: the level swing grows from its own ~17 dB to ~30 dB at 240, ~45 dB at 480, nearly a
 * chop; it replaced a vibrato, vibLfoToPitch, the user didn't like it, 2026-11-09) and glide (2026-11-10: portamento,
 * CC65 + CC5/CC37, 0 off to MIXER_GLIDE_MS; FluidSynth glides separate notes only in its each-note mode, which
 * pc_synth.sh sets; rendered: at 300 ms A3 -> A2 slides over ~250 ms. It was a detune, then for a day an attack
 * (attackVolEnv): the user heard nothing on the low half, and the top silenced short notes). Their moves during a take aren't recorded (pots 3-5's and Drive's are). FluidSynth 2.3
 * ignores CC74 (no default modulator, rendered 2026-11-06), so the filter is
 * an SF2 NRPN that offsets the cutoff generator on any SoundFont: 0 to
 * MIXER_FILTER_CENTS. The reverb is the same kind of NRPN on reverbEffectsSend
 * (generator 16), -MIXER_REVERB_SEND to +MIXER_REVERB_SEND tenths of a percent:
 * 0 dry, the middle the preset's own send, 127 full. CC91 couldn't make it dry
 * (FluidR3's saw lead has its own send) and added only 20% (rendered 2026-11-06).
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "keymap.h"
#include "looper.h"
#include "metronome.h"
#include "midi_out.h"

#define MIXER_POTS  10
#define MIXER_RAW   4095 /* the ADC's full scale */
#define MIXER_LEVEL 127
#define MIXER_TURN  3 /* levels a pot must move to count as turned (the LED bar): one-level hops are noise */
/* A pot left alone this long holds its level against a one-level hop: it needs MIXER_WAKE levels to
 * move again, then follows every level while turned. Pot 6 at 130 bpm flipped to 131 and back by
 * itself, and when other pots were turned (2026-11-06): one level is ~26 mV, the hysteresis held ~20. */
#define MIXER_SETTLE_US 500000
#define MIXER_WAKE      2
#define MIXER_FILTER_CENTS \
    (-4800) /* the cutoff at pot 4's 0; further down FluidR3's saw lead turns bright again (rendered) */
#define MIXER_REVERB_SEND   1000 /* 100%: FluidSynth clamps the sum to 0-100% */
#define MIXER_PLUCK_CENTS   7200 /* pluck at the top: the cutoff closes 6 octaves */
#define MIXER_RELEASE_TC    2400 /* release at either end: x/÷ ~4 (timecents) */
#define MIXER_TREMOLO_STEPS 480  /* tremolo depth at the top, in cB (NRPN steps of 1 cB) */
#define MIXER_GLIDE_MS      500  /* glide at the top: half a second from the last note to the new one */
#define MIXER_FX_LIVE       2    /* the pots' channels: 1 and 2 (0-1), the keys and DEMO */

typedef enum {
    MIXER_BEAT,
    MIXER_DRIVE, /* was the metronome's volume (VOLUME +/- since 2026-12-17) */
    MIXER_KEYS,
    MIXER_FILTER,
    MIXER_REVERB,
    MIXER_PHASER, /* on RADIO the tempo of the beat being made (mixer_radio); the metronome's until 2026-12-20 */
    MIXER_PLUCK, /* ADS1115 A0 */
    MIXER_GLIDE,
    MIXER_RELEASE,
    MIXER_TREMOLO, /* A3 */
} mixer_pot_t;

typedef struct {
    int32_t filt[MIXER_POTS]; /* smoothed reading, x16 */
    bool primed[MIXER_POTS];
    uint8_t pot[MIXER_POTS];        /* where each pot is, 0-127 */
    int64_t moved_us[MIXER_POTS];   /* when it was last turned; 0: not since boot */
    int64_t changed_us[MIXER_POTS]; /* when its level last changed */
    uint8_t rest[MIXER_POTS];       /* level at the last turn: moved_us needs MIXER_TURN from it */
    uint8_t beat, drive, keys, filter, reverb, phaser, pluck, glide, release, tremolo;
    bool radio;        /* the switch is on RADIO: the phaser's pot is the beat's tempo */
    bool phaser_waits; /* back on TAPE: the phaser keeps its level until its pot is turned */
    uint8_t click;     /* the metronome's volume: VOLUME +/- (mixer_click_step), not a pot */
    int8_t shape_sent; /* the live channels' pluck envelope: 1 on, 0 off, -1 unknown (resend) */
    uint8_t layer_filter[LOOPER_LAYERS], layer_reverb[LOOPER_LAYERS]; /* frozen when added */
    uint8_t layer_keys[LOOPER_LAYERS];                                /* pot 3's fader, frozen the same way */
    uint8_t layer_pluck[LOOPER_LAYERS], layer_release[LOOPER_LAYERS], layer_tremolo[LOOPER_LAYERS],
        layer_glide[LOOPER_LAYERS], layer_drive[LOOPER_LAYERS], layer_phaser[LOOPER_LAYERS];
    bool wide, layer_wide[LOOPER_LAYERS]; /* the Wide chick, now and as each layer was closed */
} mixer_t;

void mixer_init(mixer_t *m);

/* One reading of a pot (0..MIXER_RAW). Returns true when its level changed. */
bool mixer_feed(mixer_t *m, mixer_pot_t pot, int raw, int64_t now_us);

/* A velocity scaled by a level; a note never rounds down to silence unless the level is 0. */
uint8_t mixer_scale(uint8_t velocity, uint8_t level);

/* msg into out with a note on's velocity scaled (other messages copied). Returns
 * the length to send: 0 for a note on at level 0, which is left out. */
size_t mixer_apply(const uint8_t *msg, size_t len, uint8_t level, uint8_t *out);

/* Sends pot 2's, 3's, 4's, 5's, pluck's, glide's, release's or tremolo's setting to the live channels (what: for the log, once). */
void mixer_send_fx(mixer_t *m, mixer_pot_t pot, midi_send_fn send, void *ctx);

/* The Drive knob: CC MIXER_DRIVE_CC on the live channels and each loop layer's, applied per part by
 * tools/chicco_synth.c on the PC (until 2026-12-19 on the whole mix). Frozen onto a layer, and its
 * moves during a take recorded, like the filter. The drums stay clean. */
#define MIXER_DRIVE_CC 116

/* The Phaser knob (2026-12-20, the user's ask: the metronome's tempo, which it was, is the beat's anyway):
 * a slow sweep, CC MIXER_PHASER_CC, the same way as Drive and after it. */
#define MIXER_PHASER_CC 115

/* The Wide chick (fx.h): 127 on, 0 off, on the keys' channel or a layer's. tools/chicco_synth.c plays every note
 * of that part two more times, WIDE_CENTS up and down. Frozen onto a layer (wide, set by main.c before). */
#define MIXER_WIDE_CC 113

/* The TAPE/RADIO switch: on RADIO the phaser's pot leaves the phaser alone. */
void mixer_radio(mixer_t *m, bool on);

/* A pot's setting (0-127): where the pot is, but the phaser's own while RADIO has its pot. */
uint8_t mixer_level(const mixer_t *m, mixer_pot_t pot);

/* VOLUME + / - (2026-12-17): the metronome's volume a step up or down (dir +1 / -1), and sends it. */
#define MIXER_CLICK_STEP 16
void mixer_click_step(mixer_t *m, int dir, midi_send_fn send, void *ctx);

/* The metronome's volume: CC11 on METRO_CH. */
void mixer_send_click(const mixer_t *m, midi_send_fn send, void *ctx);

/* The filter at level (0-127, as pot 4) on one channel, lowered by a pluck (its level): the chicks' Rise and Tape (fx.h). */
void mixer_send_filter_to(uint8_t ch, uint8_t level, uint8_t pluck, midi_send_fn send, void *ctx);

/* What the drive, keys fader, filter or reverb pot sends at level, on one channel (a loop
 * layer playing back a recorded move; pluck: the layer's, for the filter). */
void mixer_send_pot_to(uint8_t ch, mixer_pot_t pot, uint8_t level, uint8_t pluck, midi_send_fn send,
                       void *ctx);

/* A loop layer just added: it keeps pot 3's fader, the filter and the reverb as they are now
 * (the fader: the user heard a layer recorded quiet come back at full, 2026-11-06). */
void mixer_freeze_layer(mixer_t *m, size_t layer, midi_send_fn send, void *ctx);

/* A layer's frozen fader, filter and reverb again (the PC link came up). */
void mixer_send_layer_fx(const mixer_t *m, size_t layer, midi_send_fn send, void *ctx);
