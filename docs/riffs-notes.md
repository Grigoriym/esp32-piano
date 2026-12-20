# Riffs page: full notes

Moved out of CLAUDE.md on 2026-12-17 (read on demand). How `docs/riffs.html` works and every song's history.

- `docs/riffs.html` (2026-11-03, replaced `docs/learn-piano.html`, which is in git at
  `076f9c7`): pieces to play over the EDM beat, layers (bass, chords, hook) shown bar by
  bar as key numbers, each playable in the browser (WebAudio saw + the beat). The user
  tries one and proposes changes. Pieces are the `PIECES` data at the top of its
  script (layers of keys as `notes`, `octave: -1` for a layer played an octave down, of drum pads as `pads` with
  `PADS` below (no piece uses pads since the chicks became effects); a
  piece's `plan` is its song plan). The page opens on a list of the songs; each song
  is its own view (`#<slug>`, e.g. `#2-night-drive`). 2026-11-03: #1 First Drop (bass,
  chords, arpeggio, hook; the clap roll was dropped at the user's ask, pad layers still
  work) #5 Riddim Drop (2026-11-05, rewritten for the growl "E": ROCK/DUBSTEP, a Riddim stutter on key 1 with a hole on the snare, an Answer in that hole, a high Screech, a build-up with Rise (chick 5; was a snare-pad Build); the user likes "heaviest dubstep drops" and Skrillex; page synth has a `growl` voice for pieces with `sound: 'growl'`; `render_riffs.py` takes each piece's program from its button; a layer's `program`, `octave`, `chicks` and `fx` (the toy's pot levels, from `tools/save_song.py`) are shown as tiles and make its clip send what `mixer_send_layer_fx` sends plus Echo's and Octave's notes, with pc_synth.sh's room and glide mode, since 2026-11-10: the user missed the tremolo on #10's clip) and #4 Bunker (2026-11-05, replaced #4 Sunset, which is in git at `e514df5`; SLOW ROCK/TECHNO, the user wanted something heavier, Berlin style, "let's experiment": key 1 rumbling after every kick, then "aggressive": a 16th-note sequence around key 8, a stab on every offbeat, built by layers and pots) and #3 Warehouse (2026-11-05, SLOW ROCK/TECHNO 130 bpm, Am Am Dm Em: a bass rolling on the 16ths after each kick, offbeat stabs, a one-bar hook moved up on bars 3-4) and #6 Cosmic (2026-11-06, SLOW ROCK/TECHNO: the user's keys 5 3 1 found with the filter pot; layers Melody (the user's rhythm: 5 a bar, 3 and 1 half a bar), Echo and Taps (picked from an audition, `build-host/audition/cosmic/`), Pulse and Bass (the user's own, read off MIDI captures; the bass one octave down, `songs/2026-11-06-cosmic-bass.mid`)) and #7 Song #1 (2026-11-06, the user's own four-layer loop (layer 4 Riff on 19/20/22, fader 105, filter 69, added later), read off `songs/2026-11-06-song-1.mid`: Cosmic's bass, an offbeat pulse on 12/10/8, a high A on 22/24 at the keys fader ~89) and #8 Song #2 (2026-11-08, the user's three layers read off `songs/2026-11-08-song-2.mid`: bass 1/5/3 an octave down, stabs on 8/10, a melody on 10/12/13; layers 1-2 were played with Echo + Octave on, the notes are only the pressed keys) and #9 Song #3 (2026-11-09, four layers read off
  `songs/2026-11-09-song-3.mid` and the log: the 1/5/3 bass with Echo an octave down, stabs 8/7/5, the 12/13 melody, a
  15/17/19 figure an octave up with Echo) and #10 Song #4 (2026-11-10, four layers read off `songs/2026-11-10-song-4.mid`
  and the log: a plucked 1/3/5 bass an octave down, a 10 -> 12 glide pad, a plucked 22/24/25 figure with Echo, a top-keys
  figure with Echo and tremolo) and #11 Song #5 (2026-11-11, the first saved with the `save-song` skill: three layers read off
  `songs/2026-11-11-song-5.mid` and the log: a 1/5/3 bass an octave down, a 12/10/8 offbeat pulse with some pluck, a
  32/31/27 high figure with Echo and tremolo) and #12 Song #6 (2026-12-14, one layer read off `songs/2026-12-14-song-6.mid`:
  a held note a bar, 1, 3, 13, 10 -> 12, with glide, pluck and tremolo; updated 2026-12-17 from `songs/2026-12-17-song-6.mid`: the pad with Echo, plus an Arp layer; then a third, Bell, from `songs/2026-12-17-song-6-3-layers.mid`) and #13 Song #7 (2026-12-17, one layer read off `songs/2026-12-17-song-7.mid`: the growl bass on ROCK/DUBSTEP, a held note a bar, 1, 3, 5, 4) and #14 Song #8 (2026-12-17, one Arp layer read off `songs/2026-12-17-song-8.mid`: held keys 1 3 5 4 3 2 3 4 with Arp, glide full, on the breakbeat, button NEW AGE) and #17 Song #11 (2026-12-17, four layers: Arp bass, a Pump melody, an Echo + Octave hook, a Chord + Pump pad; `render_riffs.py` doesn't play Pump yet; `save_song.py` takes Chord's and Sub's notes out like Octave's, `render_riffs.voices()` adds them back) and #18 Song #12 (2026-12-19, two layers read off `songs/2026-12-19-song-12.mid`: a held bass and an Arp + Echo + Pump line on the breakbeat, the first song with Drive per layer) and #16 Song #10 (2026-12-17, Claude's DISCO suggestion played by the user: Arp octave bass, chords, an Echo hook) and #15 Song #9 (2026-12-17, one Arp layer read off `songs/2026-12-17-song-9.mid`: held keys 1 2 4 5 3, pluck high, on DISCO/MONDAY; the page synth's `BEATS` takes 32-step beats since); a piece with `compact: true` (`save_song.py`'s default since 2026-11-11, the user's ask)
  opens with a one-screen summary: a row per layer, its keys, sound, chicks, Volume and Effects knobs, one loop pass and #2 Night Drive (F G Am Am: a bass on the breakbeat's kicks plus an octave pickup, held chords, hook; its first bass was four-on-the-floor and fought the breakbeat). Each song names
  its `button` and `beat` (#1 DISCO/EDM, #2 MARCH/BREAKS); the page synth's `BEATS`
  copies main/rhythm.c's patterns (change both), the clips read rhythm.c. After changing a chord or `matrix_diodes`: `tools/check_riff_chords.py`
  (some key sets are held back and would never sound). Its Listen buttons play
  "as the toy plays it" (clips from `tools/render_riffs.py`: the same FluidSynth and
  FluidR3, the EDM beat and velocities read from the firmware sources, into gitignored
  `docs/riffs-audio/`; rerun after changing a piece or those) or "page synth" (WebAudio
  saw + a made-up kit; the user liked that beat better than the toy's, 2026-11-03).
  Rendering #1 at `pc_synth.sh`'s gain 1.0 peaks ~9 dB over full scale (the script uses
  0.3). The live gain is 1.0 too: a keys riff over a techno beat rendered at it clips 0.01-0.04% of samples
  (2026-11-09, up to max reverb): not the cause of anything heard so far.
- #19 Song #13 (2026-12-20, three layers read off `songs/2026-12-20-song-13.mid`: held octaves in the bass, one-key Chord + Wide chords Am F C G, a slow tune with Echo; DISCO/MONDAY, in the mood of Smalltown Boy, from Claude's suggestion).
- #20 Song #14 (2026-12-20, one layer read off `songs/2026-12-20-song-14.mid`: a held-note bass 1 7 4 5 3 6 5 with Echo + Pump, Drive 55; DISCO/MONDAY).
