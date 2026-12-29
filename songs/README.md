# Songs made on the toy

Each one: a `.mid` (what the toy sent, captured on the PC) and an `.mp3` rendered
from it with the toy's sounds (FluidSynth, FluidR3 + `build-host/cat.sf2` +
`build-host/edm_kit.sf2`).

How a song is captured, while its loop plays (service running):

    timeout -s INT 40 arecordmidi -p "Chicco Piano" -b 60 -t 1000 out.mid

The capture doesn't hold the sounds: the toy sends them when a loop starts or a
style button is pressed, before the capture. They are in the toy's log
(`build-host/toy-serial.log`: `MIDI  program N`, `layer N keeps keys K, filter F, reverb R`)
since 2026-11-06; before that they were assumed. A track with program changes is put
in front, so they're what the song was played with, not read from it.

- `2026-11-03-first-song`: the first song, made in EDM mode: piece #1 of
  `docs/riffs.html` stacked in the looper, 4 bars at 124 bpm. Sounds assumed: saw
  lead (81) on every key and loop channel, the EDM kit (drum program 30).
- `2026-11-06-cosmic-bass`: the user's bass line for #6 Cosmic, one loop layer (channel 3)
  under the metronome at 130 bpm (channel 9), keys at octave −1 (notes 21/24/28 = keys 1/3/5
  an octave down). 2 bars, 3693 ms a pass. Written out as the Cosmic `Bass` layer in
  `docs/riffs.html`. No mp3: the sound wasn't captured.
- `2026-11-06-song-1`: "Song #1", three loop layers (channels 3-5) over SLOW ROCK's TECHNO beat at
  130 bpm with the metronome clicking (channel 9). 2 bars, 3693 ms a pass, ~10 passes captured
  while it played. Sounds from the toy's log, not assumed: saw lead (81) on all three layers
  (layer 3 kept the keys fader at 89), filter open, reverb send +100% (the pots at 127), EDM kit
  (30); the metronome's woodblock (115), dry. Rendered with `pc_synth.sh`'s reverb room, gain 0.3.
- `2026-11-06-song-1-layer-4`: Song #1 again after a fourth layer (channel 6: keys 19/20/22, keys fader
  105, filter 69). Captured raw (no sounds in front). The beat and metronome here sit 86 ms after the
  loop's start (a DISCO/SLOW ROCK switch moved them); layer 4 was played to the beat.
- `2026-11-08-song-2`: "Song #2", three loop layers (channels 3-5) over SLOW ROCK's TECHNO beat at 130 bpm with the
  metronome (channel 9), ~5 passes, 3692 ms a pass. Layers 1-2 were recorded with Echo + Octave on (their repeats
  at velocity 38/26/18 and +12 copies are in the capture); layer 1 at octave −1 (notes 21/24/28 = keys 1/3/5).
  From the log: layer 1 keys 114, filter 53, reverb 127; layers 2-3 keys/filter/reverb 127; the style button and
  layer programs weren't in the log (truncated at a service restart): saw lead and SLOW ROCK assumed from the
  130 bpm beat. Written out as `#8 Song #2` in `docs/riffs.html`. No mp3.
- `2026-11-09-song-3`: "Song #3", four loop layers (channels 3-6) over SLOW ROCK's TECHNO beat at 130 bpm with the
  metronome (channel 9), 4 passes, 3692 ms a pass, all identical. From the log: saw lead (81) on every layer, keys
  fader 127; layer 1 Echo on, octave −1 (notes 21/24/28 = keys 1/3/5), filter 127, reverb 75; layer 2 filter 104,
  reverb 75; layer 3 filter 127, reverb 75; layer 4 Echo on, octave +1 (69/72/76 = keys 15/17/19), filter 127, reverb
  127. The Echo repeats are in the capture (velocity 35/22/14/8 after the pressed 55). Written out as `#9 Song #3` in
  `docs/riffs.html`. No mp3.
- `2026-11-10-song-4`: "Song #4" (riffs #10), four loop layers (channels 3-6) over SLOW ROCK's TECHNO beat at 130 bpm
  with the metronome (channel 9). 2 bars, 3692 ms a pass, ten passes captured, all the same. Sounds from the toy's log:
  saw lead (81) on every layer; layer 1 (keys 1/3/5, octave −1) pluck 59, release 107, reverb 127; layer 2 (10 → 12)
  glide 110, pluck 85; layer 3 (22/24/25, Echo on) pluck 127, reverb 57, keys fader 122; layer 4 (27-32, Echo on)
  tremolo 58, reverb 127. Pluck, glide and tremolo are pot levels (`main/mixer.h`), not in the capture.
- `2026-11-11-song-5.mid`: riffs #11 Song #5, three layers on SLOW ROCK (TECHNO, 130 bpm) with the metronome
  (channel 9). 2 bars, 3692 ms a pass, ten passes captured, all the same. Saved with the `save-song` skill; settings
  from the toy's `LAYER N:` log lines: saw lead (81) on every layer; layer 1 Bass (keys 1/5/3, octave −1) filter,
  reverb, release 127; layer 2 Pulse (12/10/8) filter 120, reverb 102, pluck 60, release 63; layer 3 High (32/31/27,
  29+31, Echo on) reverb 117, release 112, tremolo 37.
- `2026-12-14-song-6.mid`: riffs #12 Song #6, one layer (Pad: 1, 3, 13, 10 -> 12, one held note a bar, saw lead, glide ~middle, pluck middle, tremolo 57, reverb 46, release 70, filter 127) over SLOW ROCK/TECHNO 130 bpm with the metronome, 4 bars, 3 passes captured. The first loop made on the boom box knob plate.
- `2026-12-17-song-6.mid`: riffs #12 Song #6 updated: the Pad again (Echo on now, 12 a 16th earlier, release 79, glide 63, pluck 63, reverb 45) plus layer 2 Arp (Arp + Echo, held 17/19, 20/19, 17/15, 17/15), same saw lead and knobs, SLOW ROCK/TECHNO 130 bpm, metronome, 4 bars, 2 passes captured.
- `2026-12-17-song-6-3-layers.mid`: riffs #12 Song #6 with layer 3 Bell (keys 31/29, saw lead, no chicks, reverb 127, pluck 0, release 27, tremolo 19, glide 34); Pad and Arp replayed almost the same (Arp bar 4 ends on 19, not 15) and read from this one; 2 passes captured.
- `2026-12-17-song-7.mid`: riffs #13 Song #7, one layer (Growl: 1, 3, 5, 4, a held note a bar, growl bass program 38, filter 69, reverb 41, release 93, tremolo 14, pluck/glide 0) over ROCK/DUBSTEP 140 bpm with the metronome, 4 bars, 2 passes captured.
- `2026-12-17-song-8.mid`: riffs #14 Song #8, one layer (synth with Arp, keys 1 3 5 4 3 2 3 4 held, glide 127, reverb 113), played on MARCH's breakbeat (now NEW AGE) at 124 bpm with the metronome, 3 passes.
- `2026-12-17-song-9.mid`: riffs #15 Song #9, one layer (synth with Arp, keys 1 2 4 5 3 held, pluck 108, filter open, tremolo 66, glide 69) on DISCO/MONDAY 130 bpm with the metronome, 3 passes.
- `2026-12-17-song-10.mid`: riffs #16 Song #10, three layers (Arp bass 1+8 / 6+13 / 7+14, held chords 15+17+19, 20+22+24, 21+23+25 with reverb 97 and release 93, a hook 22 21 19 20 21 with Echo) on DISCO/MONDAY 130 bpm, 2 passes. Live it clipped: the PC's output peaked +6.3 dB over full scale (pw-record f32 of chicco_tone_out), the rasp the user heard; FluidSynth's gain went 1.0 -> 0.4 after it.
- `2026-12-17-song-11.mid`: riffs #17 Song #11, four layers on DISCO/MONDAY 130 bpm with the metronome, Drive 44, Beat 125: the Arp octave bass, a melody of single keys 16-19 with Arp + Echo + Pump, a hook 26 24 25 23 with Echo + Octave, a pad 8 / 13 / 14 with Chord + Pump; 2 passes. (Replaces the two-layer capture of the same name, which is in git.)
- `2026-12-19-song-12.mid`: riffs #18 Song #12, two layers (Bass: held keys 1 4 3 6 4 3 2, no chicks, Drive 43; Arp line: 22 24 / 22 24 / 25 24 / 25 23 with Arp + Echo + Pump, Drive 58) on NEW AGE/BREAKS 124 bpm with the metronome, 1 pass of 8 bars: layer 2 is silent in its bars 5-8 (an undo had left the loop doubled, fixed the same day); the page has the 4 bars as meant. The page also has a Pad and a Hook, suggestions not in this capture.
- `2026-12-20-song-13.mid`: riffs #19 Song #13, three layers (Bass: held octaves 1+8 / 6+13 / 3+10 / 7+14, filter 76, pluck 76, release 29, Drive 24; Cold chords: 8 6 10 7 held with Chord + Wide, reverb 95; Lonely tune: 19 22 / 20 19 / 21 19 / 18 16 with Echo, glide 39, reverb 101) on DISCO/MONDAY 130 bpm with the metronome, 4 bars, 4 passes captured. In the mood of Smalltown Boy.
- `2026-12-20-song-14.mid`: riffs #20 Song #14, one layer (Bass: held keys 1 / 7 / 4 5 / 3 6 5 with Echo + Pump, filter 95, pluck 76, release 44, Drive 55, reverb 0) on DISCO/MONDAY 130 bpm with the metronome, Beat 127, 4 bars, 4 passes captured.
- `2026-12-20-song-14-2-layers.mid`: riffs #20 Song #14 updated: the Bass again (pluck 77, release 43, the rest the same) plus layer 2 Arp pulse (Arp + Pump, key 17 held, 19 tapped about once a beat; filter 127, reverb 127, pluck 74, release 127, glide 45, Drive 41, Phaser 127), 4 passes captured.
- `2026-12-20-song-14-3-layers.mid`: riffs #20 Song #14 with layer 3 High tune (26 25 24 / 23 24 25 / 24 22 / 25 24 23 22 with Echo; filter 99, reverb 98, pluck 0, release 85, glide 41, Drive 36, Phaser 0); Bass and Arp pulse unchanged, 4 passes captured.
- `2026-12-29-song-15.mid`: riffs #21 Song #15, one layer (Bass: held keys 8 / 7 / 4 / 5, octave -1, with Pump; filter, reverb, release, glide 127, pluck 0, Drive 56) on SLOW ROCK/TECHNO 130 bpm with the metronome, Beat 127, 4 bars, 2 passes captured.
- `2026-12-29-song-16.mid`: riffs #22 Song #16, one layer (Bass: held octaves 1+8 / 7+14 / 3+10 / 6+13 5+12, octave -1, with Echo; filter 86, reverb 58, release 32, glide 20, Drive 38, Phaser 33, pluck 0) on DISCO/MONDAY 130 bpm with the metronome, Beat 127, 4 bars, 4 passes captured.
