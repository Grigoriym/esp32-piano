# esp32-piano: new brains for a toy keyboard

## Concept
A Chicco toy keyboard (flea market, 2026-10-11) gets an ESP32 inside that
reads its keys and buttons. What it does with them is **not decided yet**,
the user picks once the toy is opened (milestone 1):
- **A. MIDI controller**: the ESP32 sends the keys as MIDI (over WiFi), and a synth
  on the PC or phone makes the sound.
- **B. Own synth**: the ESP32 makes the sound itself (I2S amp module into
  the toy's own speaker); the style buttons pick sounds or patterns.
- Both: same key scanning, the output is a setting.

The toy's own electronics are a sound chip (probably a chip-on-board blob)
that also scans the keys. It gets replaced or bypassed, not reused.

Sibling projects (`../`): `esp32-desk-display` and `esp32-mukklet` (the
reference for code to lift: build setup, CI, host tests, WiFi, secrets),
`esp32-hw-checks` (bring-up tests: a new module gets checked there first).
The planning home is `../grappim-watcher` (ESP32 sphere, `docs/esp32/`).

## Shared ESP32 docs
One source of truth per fact, never a copy (the user's rule, 2026-10-03):
- **Everything about a part** (pinout, voltage, quirks, measurements, test
  status, how many owned), **including the toy itself**: its
  entry in the **Homebox inventory** (`http://192.168.0.139:34899`).
  `python3 ../grappim-watcher/docs/esp32/inventory/parts.py show Chicco`
  prints the toy's entry; plain `parts.py` lists everything (`find
  <text>` searches). Read-only. Check it before suggesting a part or a
  purchase. It doesn't track what's free or which project uses a part: ask
  the user. Writes (new facts) go through the API one entry at a time with the user's OK, never
  silently; how: `../grappim-watcher/docs/esp32/inventory/README.md`.
  Notes there are capped at ~1000 characters: long material (the key
  matrix map, teardown photos) lives in this repo and the entry links here.
- The toy and other whole devices carry the **`Salvage`** tag; their
  description reads `<state>. Project: <name>. Useful inside: <...>`.
  Update it as the toy gets opened and modified.
- Rules for any ESP32 project: `../grappim-watcher/docs/esp32/`
  `WIRING_RULES.md` (usable GPIOs, power, cables),
  `ENCLOSURE_PLAYBOOK.md`, `FIRMWARE_PLAYBOOK.md` (flash and serial
  traps, code shape, the four checks). Flashing: the `esp32-flash-verify`
  skill.

**Rule: a new fact about a part goes in its Homebox entry, not here.** This
file keeps what is this project's own: the matrix map, pins, decisions,
milestones.

## Parts likely to be used
- An ESP32 DevKit 30-pin for the breadboard stage. The final board is
  decided by what fits inside the toy.
- `Audio converter & amplifier module (I2S)` for direction B.
- `LiPo charge/discharge module` / `USB-C breakout` only if the user wants
  it rechargeable instead of the toy's battery box.
- 1N4148 diodes if the key matrix has no diodes and chords ghost.

## Rules for this project
- **Nothing irreversible without the user's OK**: no cutting traces,
  desoldering or drilling the case until they agree to that specific step.
  First check the toy works as bought (batteries in, try every button) and
  write down what it does.
- **Measure, don't guess**: the matrix layout, which lines are rows and
  which are columns, and the battery voltage under load get measured with a
  multimeter, not inferred from photos.
- **Read the meter's display in beep mode, don't only listen**: some lines
  on the key board run through black printed bars and read ~280-300 Ω,
  above the beep threshold. A silent pair is not proof of no connection
  (4-wire wire 3 looked dead until read in Ω).
- **A beep doesn't give a motor's polarity** (2026-11-29): the winding is a few ohms, so both wires beep to both supply contacts. I
  wrote "bare = minus" off a beep; the user's own double-check caught it, the DC volts while running settled it.
- **"0 Ohm" in a reply may be `0.L` (open)** (2026-11-29, boom box head): first ask what the meter shows with the probes apart.
- **Photos are not readings**: pad type, pin labels and markings read off
  a phone photo were wrong twice (carbon vs metal pads, `EF`/`AB` label
  list). Ask for a sharp straight-on close-up before writing them anywhere.
  Trace routes too: on 2026-10-23 two of my photo tracings were wrong (a line
  that was key 1's, a route between parallel jogging lines). What worked: the
  user follows the line on the board and draws it on the photo.
- **The meter can't reach copper under the green coating**: probe bare pads,
  combs or ringed holes. A silent probe on a coated trace proves nothing.
- **ESP32 on the toy's lines: toy batteries out.** The chip ran straight from
  the batteries (up to ~6.4 V fresh); with it removed, the only voltage on
  the lines is the ESP32's 3.3 V. Firmware only pulls lines low, never
  drives them high.

## Build
ESP-IDF project at the repo root, target **esp32s3** since 2026-11-21 (`sdkconfig.defaults`: 16 MB flash in DIO,
large single app partition, PSRAM off; `bootloader_components/` = the patched bootloader the board's XMC flash needs,
copied from `../esp32-hw-checks/s3-selftest`, must match the IDF version) plus a 1000 Hz tick (the key scan aims to run
every 2 ms). First build in a fresh checkout: `cp main/wifi_secrets.h.example
main/wifi_secrets.h` (fill in, gitignored; same network as mukklet), then
`. ~/esp/esp-idf/export.sh && idf.py set-target esp32s3 && idf.py build`. Flash
with the `esp32-flash-verify` skill. After changing `sdkconfig.defaults`:
`rm sdkconfig` and build again.
- `main/display.c`, `canvas.c`, `font.c`, `font_data.c` (+ `tools/gen_font.py`)
  are lifted from mukklet (pins changed); `ui.c` (pure, host-tested) draws
  the screen, `screen.c` runs it in its own task on core 1 and redraws when
  the state `main.c` hands it (`screen_set`, every scan) changes.
- `main/main.c`: key scan through the MCP23017 (I2C 0x20 on D21/D22; rows
  `AB0`–`AB7` on port A pulled low one at a time, columns `EF0`–`EF7` on port B
  read, the chip's pull-ups), serial log, glue. The logic is in pure files
  (no ESP-IDF includes, host-tested): `matrix.c` (debounce 3 scans, ghost
  rectangles; a press that may be a ghost is held back), `keymap.c` (names
  and what every key and button plays), `demo.c` (DEMO: Megalovania intro,
  channel 2, 100 bpm, velocity 70), `looper.c` (RECORD/REPLAY/BLUE BIRD: a looper
  that starts at the first note; with the beat on, or else the metronome clicking (2026-11-06: a loop to
  the metronome alone was 3709 ms against its 3692 ms 2 bars and drifted) (`looper_set_grid`, from main
  every scan) it starts on that note's bar line, its length is first note to
  RECORD rounded to whole bars (from the bar line, a bass begun on step 6 made a
  5-bar loop with an empty bar, 2026-11-03), notes past the end before the first
  note's place wrap to the start, a note held over the end rings on into the start, a late RECORD's next-pass notes
  are dropped; an added layer (2026-12-16) wraps its notes past the end that come before its own first note, and if
  any come later (a phrase longer than the loop) the loop grows a pass instead: the user wants nothing eaten and nothing
  laid over the start (before, the held last note was cut at the wrap and a layer dropped everything past the end); RECORD while playing adds a layer, heard once closed; a closing RECORD before the end of the pass it rounds to keeps recording to that end (a second RECORD closes at once); **a take holds `LOOPER_DUB_EVENTS` 2048 events, the loop `LOOPER_MAX_EVENTS` 4096** (2026-12-17: they were 512/1024 and a 7.4 s layer with Arp + Echo, 257 notes, filled the take at ~6.4 s: the rest was dropped silently, the user's "eaten up at the end" twice; I first blamed the RECORD timing. Now the toy logs `loop: layer full, its end was dropped`; the toy log's `loop plays (N notes ...)` is the count to check); recorded over several passes (second RECORD rounded to
  whole passes from the pass start nearest the first) the loop grows to that many passes, older layers repeated, up to
  8 (the user, 2026-11-06: a part, then a pass of silence; before, every pass stacked into one) (up to 4, keys on
  channels 3-6 each with its instrument, drums on 10), BLUE BIRD undoes
  one (the knob's press until 2026-11-08; BLUE BIRD was an open hi-hat); `looper_mute` silences a layer and brings it
  back, on the next bar line with a beat/metronome, else at once (2026-11-08, the Layers screen, below); RESET erases it), `rhythm.c` (SELECT: a drum
  beat per style button, one bar of `x`/`X`/`.` steps per drum; while it plays a style button changes only the
  keys' sound, not the beat or its kit (the user, 2026-11-06: it used to switch at the beat's bar line and moved the
  beat off a playing loop); velocity 70, not recorded by the looper). They send through
  `midi_out.h`'s callback. The line-pair finder that mapped the grid is in git (`233c8c3`).
- `main/encoder.c` + `encoder_decode.c` (KY-040, from mukklet, without its press
  gestures): `main.c` turns knob events into the screen shown and logs `KNOB ...`.
  `groove.c` (pure, 2026-11-03) keeps the beat's step grid (the strip's and matrix's beat count). Its Groove screen (the
  beat's bar, the player's presses early/late) was removed 2026-12-16 at the user's ask; its press-timing functions
  stay in the file, unused. Knob screens since: Status, Play, Layers, Debug, Check.
  `mixer.c` (pure, 2026-11-04; 10 pots since 2026-11-09, 8 of them on two ADS1115s, see Next step): the 3 pots (ADC1, read every 10 ms, smoothed, hysteresis
  tested against +-20 counts; each read is the mean of 8; a pot left alone 0.5 s needs 2 levels to move again (`MIXER_WAKE`: the tempo flipped 130/131 by itself and when other pots turned, 2026-11-06); the LED bar only for a move of 3 levels
  or an end, `MIXER_TURN`: a key press tipped pot 3 a level and lit the bar white, 2026-11-05) scale note-on velocities: pot 1 the beat (level 0 drops the note on); pot 2 is the
  metronome's volume since 2026-11-06 (CC11 on its channel; before, the newest loop layer's level with a pick-up
  after an undo, the user: "too much, I can rerecord"; layers now play as recorded); pot 3 is the live keys' fader since 2026-11-06, CC11 on channel 1 (a held note follows it; velocity didn't move held notes and the growl ignores velocity). The
  looper records unscaled. VOLUME +/- stays the master (CC7). Serial: `POT   beat|layer|keys|filter|reverb N`.
  Pots 7-10 (2026-11-09) on the ADS1115: see Next step. Pots 4-5 (2026-11-06, wired and flashed): filter on D35, reverb on VP, on the live channels 1-2 (keys, DEMO); a loop
  layer keeps the filter and reverb it was recorded with (`mixer_freeze_layer` when `n_layers` grows, onto its own
  channel; the user: "we shouldn't touch the recordings"). Since 2026-11-07 a layer also records the moves of pots 3-5 (keys fader, filter, reverb) made during its take (`looper_pot`, stored as CC 102+pot, played as CC11/NRPN on its channel, the take's starting value first; the user: a reverb turned while recording was lost). Not the drums,
  sent at most every 30 ms and again when the PC link comes up. FluidSynth 2.3.4 ignores CC74 (rendered: no change),
  so the filter is the SF2 NRPN (99=120, 98=8 initialFilterFc, LSB 38 before MSB 6), 0 to -4800 cents; it
  survives a program change; past ~-5000 FluidR3's saw lead gets brighter again. Reverb: the same NRPN on gen 16
  (reverbEffectsSend), -100% to +100% (0 dry, middle = the preset's own, 127 full). CC91 was inaudible (the user: "no
  diff"): FluidSynth's default room left the tail ~57 dB under the note, CC91 adds only 20%, and the saw lead has its
  own send, so CC91 0 wasn't dry. `pc_synth.sh` sets the room: room-size 1.0, damp 0, level 1, width 1 (the user's
  pick C of three rendered rooms, 2026-11-06). LED bar per pot: 1 green, 2 pink (click
  volume), 3 white, 4 blue (filter), 5 violet (reverb), 6 warm white (click tempo); 7-10 orange, teal, lime, magenta (pluck, glide, release, tremolo). Only D33 and VN
  are ADC pots since 2026-11-09 (D32, D34, D35, VP free). An unwired ADC pin floats: wire before flashing.
  **Pot names (2026-11-06, the user grouped them on the box):** three sections of two, Volume (beat = pot 1, keys = pot 3),
  Effects (filter = 4, reverb = 5), Metronome (tempo = 6, volume = 2). Docs for the player use these names, not
  numbers; the numbers stay the code's and wiring's order (pin, `mixer_pot_t`).
  `metronome.c` (pure, 2026-11-06, the user's ask): FROG (was a low tom) toggles a woodblock click (program 115, beat 1
  note 84, others 77) on its own channel 9 (`METRO_CH` 8), sent 150 ms ahead like the beat, dry (CC91 0 + reverb-send
  NRPN -100%, no filter: the user); never recorded. Pot 6 on VN (the last ADC1 pin) is its tempo, 60-180 bpm, pot 2
  its volume (the user's picks); a new tempo carries on from the last click. While the
  beat plays it follows the beat's grid. FROG on during a playing loop starts it on the loop's bar line (`metro_align`);
  a tempo change keeps the bar count. The header of every screen shows `Click N bpm` (greyed while off) with a dot flashing on each
  click, red on beat 1 (`metro_flash`, the click's own time, not the send's); it takes DEMO's place there. More pots would need an analog chip (ADS1115 / a 4067 mux; none in Homebox): an MCP23017 is digital only.
  `fx.c` (pure, 2026-11-06, the user's ask): the 8 chicks are effects on the live keys (they were drums): chick 1 Echo
  (3 repeats, dotted 8th, 70% each, channel 11), 2 Hold (CC64), 3 Octave, 4 Arp (held keys up, 16ths), 5 Rise
  (1 bar: bend +1 octave, filter opens), 6 Tape (half a bar: keys and loop bend -1 octave, keys go dark, then stop),
  7 Stutter (held: retrigger on 16ths), 8 Wide (two copies +-12 cents on channels 12-13). Grid: the beat's, else the
  metronome's tempo. Bend range 12 (RPN, `fx_setup`, at boot and link-up). `send_midi` copies every CC and program on
  channel 1 to channels 11-13. Rendered first: bend RPN and CC64 work; CC93 chorus and CC10 pan did nothing on the saw
  lead. The looper records the notes the chicks make (`take.c`, pure, 2026-11-08, the user's ask: a take with Echo
  and Octave played back plain): Echo's repeats, Octave, Arp, Stutter, Hold as late note offs, the keys' notes on the layer's
  channel, Echo's repeats on the layer's own echo channel since 2026-12-16 (`LOOP_ECHO_CH`: MIDI 7, 8, 14, 15 for layers
  1-4, the last free channels; same program and frozen pots as the layer). Before, echoes shared the layer's channel and
  an echo over its still-held key was left out (it cut held notes to 350 ms, 2026-11-08), so held notes recorded without
  their echoes (the user noticed; a capture showed 1.9 s notes, 0.35 s repeats). Not Wide, Rise, Tape (channel-wide bends/copies).
  **Chick numbers are the user's** (2026-11-06): 1-4 the top row from the left, 5-8 the bottom row from the left;
  chick 8 is next to the style buttons at the BLUES end (first written as "T1", backwards: Echo sat on chick 8).
  Every screen's bottom row shows them by initial, `E H O A  R T S W` = chicks 1-8,
  lit cyan while on (Rise/Tape while running, Stutter while held; `ui_state_t.fx`, 2026-11-06, the user's ask).
  `leds.c` (pure) + `strip.c` (RMT, WS2812 on TX2, channels capped at 24/255 on 3V3):
  LEDs 1-4 the layers in cyan/magenta/yellow/orange (the newest brighter, recording blinks
  red), 5-8 the beat's count (all turned 2 along the strip, `LEDS_TURN`: the strip lies in a circle, the user
  wanted the beat on strip LEDs 7, 8, 1, 2, 2026-11-05); a pot turned shows its level as a bar for 1.5 s. All 3 pots
  read 0-127 over their travel (2026-11-04); mid-travel they can jitter, see Open items.
  **Layers screen** (2026-11-08, the user's ask after "is it a groovebox?": performing a song from one loop by
  muting layers): the fourth knob screen, one row per layer (LED colour, sound, on / muted / mute at bar / rec). The
  knob walks its rows before the next screen (`ui_knob_turn`, host-tested); its press mutes the row's layer. A muted
  layer is dim on the strip. `tools/loop_check.py` doesn't know mutes yet: a muted pass reads as missing notes.
  Next planned: the ADS1115 pots as one fader per layer.
  **Spectrum screen** (2026-12-17; first an oscilloscope wave, the user: "they look the same", then "let's try the spectrum"; enum `UI_SCREEN_SCOPE`, lines still `SCOPE`): 32 bars, bass orange, middle green, highs blue; `tools/scope.py` sends 32 band levels (40 Hz-16 kHz log, -60..0 dB as 0..63, falling 4 a picture), run with linuxbrew's python3 (numpy). Before it, the wave version: (order Status, Play,
  Layers, Debug, Scope, Check). `tools/scope.py` (started by `pc_synth.sh`, plain Python: the service's `/usr/bin/python3`
  has no numpy, a numpy version crash-looped) records the `chicco_tone` sink with `pw-record`, 20 times a second
  sends 25 ms from a rising zero crossing, autoscaled, as `SCOPE` + 292 chars ('0'+0..63) to the bridge on
  127.0.0.1:21930; the bridge writes it down the cable, `midi_link.c` keeps the latest (`midi_link_scope`), `ui.c`
  draws one column a point; "no sound from the PC" after 1 s without one. UART RX buffer 2048 for the long lines.
  `stats.c` (2026-11-06, the user felt the chip warm): the fifth knob screen, Debug (each core's load from the idle
  tasks' run time, `CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS`; free and lowest RAM, WiFi dBm, the longest scan gap,
  a scan pass's work average / longest, uptime), and a `STATS ...` log line every 10 s. First reading: core 0 ~60%
  busy, a scan pass ~5.3 ms of work (worst 7.7), so the scan runs every ~7 ms, not the 2 ms the notes assume (debounce
  3 scans = ~21 ms, not 6). Not looked into yet; core 1 (screen) 2-5%, heap 160 KB.
  `chord.c` (pure) names the held keys for `ui.c`'s Play screen; `FONT_BIG`
  (`tools/gen_font.py`, ASCII only) is its big chord name.
- `main/wifi.c` (from mukklet, power save off: it holds packets up to a
  beacon interval) and `main/midi_link.c`: MIDI over UDP, protocol in
  `main/midi_link.h`. The toy is `chicco-piano.local` (mDNS, port 21928); the
  PC sends `HELLO` once a second, the toy sends each MIDI message twice with a
  sequence number back to where the HELLO came from. Since 2026-11-03 each packet also
  carries the toy's send time and a delay: the beat, DEMO and loop run
  `MIDI_LINK_LEAD_US` (60 ms) ahead and the bridge plays them at their time (toy
  clock mapped from the fastest packets of the last 5 s); live keys play at once.
  Measured over WiFi with 4-35 ms ping: beat steps within 0.8 ms of the grid, was up
  to 24 ms off (audible hiccups). The bridge logs each timed message that came after
  its time (`late: X ms ...`) and each live note slower than 30 ms over the fastest
  recent packets (`slow key: X ms ...`). **Since 2026-11-03 the same packets also go over
  the USB cable** (console UART at 921600, frames `0xF5 len packet sum` between the
  log lines, sent while the bridge says `HELLO` on the cable): the bridge plays
  whichever copy comes first (shared sequence number) and logs `playing what comes
  over the cable|WiFi` when that changes. Either works alone. The toy's log lines
  then go to `build-host/toy-serial.log` (truncated at each service start). Lead raised to 150 ms on 2026-11-03: at
  60 ms, 4-26 of ~2000 timed messages a minute came late.
  2026-11-04: the WiFi send has its own task and queue (`midi_link.c`): a blocking
  `sendto` used to hold up the scan loop, the beat and the cable copy. Stall logs: the toy
  prints `SCAN  stalled X ms` / `WiFi send blocked X ms`, the bridge `bridge busy`,
  `bridge woke ... late`, `late: ... over the cable|WiFi` and `its other copy came X ms
  after`. **Root cause of the last hiccups (2026-11-04):** the bridge looked up
  `chicco-piano.local` once a second inside its main loop; every ~2 min the mDNS cache
  entry runs out and the lookup blocks 220-290 ms, so nothing was read or played (both
  paths late together, a burst every ~122 s). The lookup now runs in its own thread;
  after that the lookups were still slow at the 2-min marks and nothing came late, and
  the user heard no hiccups. Never block in the bridge's main loop.
- `tools/piano_bridge.c` (PC, links `-lasound`): owns the ALSA port
  "Chicco Piano" (stays while it runs, toy on or off), says HELLO, drops the
  copies. `tools/pc_synth.sh` builds it into `build-host/`, starts it with
  FluidSynth and keeps the route between them.
- `tools/chicco-piano.service`: systemd user service running `pc_synth.sh`.
  **On demand only, never enabled** (no `[Install]` section since 2026-10-24,
  the user's call: running all day it made the desktop's audio crackle, see
  Traps). Linked, not enabled, in `~/.config/systemd/user/`. Log:
  `journalctl --user -u chicco-piano`. The path in it is hardcoded to
  `~/proj/grappim/esp32-piano`.
- `tools/chicco-piano.desktop`: "Chicco Piano" in the app menu (symlink in
  `~/.local/share/applications/`, 2026-10-22), runs
  `tools/chicco-piano-launch.sh`: links the unit if it isn't (a `disable`
  removes the link) and (re)starts it; right-click **Stop** stops it. Path
  hardcoded too.
- `docs/cheatsheet.html`: what every button and knob does (only that since 2026-11-07, the user's ask; the keyboard,
  the Megalovania opening, the metronome and the Sinan Sakić chords are in git at `81a7e2d`). Local only: the user
  doesn't use artifacts (2026-11-05: "all docs we have offline"); an old published
  copy exists, don't republish it.
- EDM mode (2026-11-03, the user wants to make simple electronic music, not learn
  piano): DISCO or MARCH (`keymap_is_edm`; MARCH's trumpet and march beat gone, its
  beat is `BREAKS`, a 124 bpm breakbeat, the user's ask; SLOW ROCK since 2026-11-05, beat `TECHNO`, 130 bpm, 16th hats, its 12/8 slow rock and piano gone, RESET still gives piano;
  ROCK since 2026-11-05 too, dubstep: beat `DUBSTEP` 140 bpm half-time (kick 1, snare+clap on 3), keys play the growl bass, program 38
  from `tools/gen_growl_sf2.py` (voice `reese_square`, the user's pick "E" of an audition of 7 rendered drops: three detuned
  squares + one an octave up, crushed and driven, one looped one-bar sample per key 1-21 at 22 kHz, a clean sine sub; velocity
  modulators zeroed so the soft EDM keys are full loudness. Disliked before it: a filter-sweep wobble ("toy-like", then "a brown
  sound"), a vowel wobble ("I don't like it"); in the audition reese and riddim liked, dive not, metal mixed; the voices stay in the file), loaded last by `pc_synth.sh`; its cat is off the
  button (the user: keep the cat files). `DEFAULT_STYLE` (SELECT before any style button, and after RESET) is BLUES now) makes the keys play only A natural minor (`keymap_key_note`: key 1 =
  A1, 7 keys an octave, key 8 = A2), keys at velocity 55, beat `EDM` 124 bpm four on the floor at
  110/127 (the saw lead drowned the beat twice). Its drums are kit 30 (`EDM_KIT`), built by
  `tools/gen_edm_kit_sf2.py` (synthesized: the page synth's kick/clap/hats, which the
  user liked better than FluidR3's, plus the pads' other notes), loaded after FluidR3 by
  `pc_synth.sh` (FluidR3 has no drum program 30). Every other style sends kit 0.
  Its sounds go through tanh drive 2.5 (`DRIVE`, the user asked for a louder beat):
  rendered, the kit averages ~4 dB over FluidR3's standard kit, ~6 dB over undriven (2026-11-03). Another style button or RESET ends it.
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
  a held note a bar, 1, 3, 13, 10 -> 12, with glide, pluck and tremolo; updated 2026-12-17 from `songs/2026-12-17-song-6.mid`: the pad with Echo, plus an Arp layer; then a third, Bell, from `songs/2026-12-17-song-6-3-layers.mid`) and #13 Song #7 (2026-12-17, one layer read off `songs/2026-12-17-song-7.mid`: the growl bass on ROCK/DUBSTEP, a held note a bar, 1, 3, 5, 4) and #14 Song #8 (2026-12-17, one Arp layer read off `songs/2026-12-17-song-8.mid`: held keys 1 3 5 4 3 2 3 4 with Arp, glide full, on the breakbeat, button NEW AGE) and #17 Song #11 (2026-12-17, four layers: Arp bass, a Pump melody, an Echo + Octave hook, a Chord + Pump pad; `render_riffs.py` doesn't play Pump yet; `save_song.py` takes Chord's and Sub's notes out like Octave's, `render_riffs.voices()` adds them back) and #16 Song #10 (2026-12-17, Claude's DISCO suggestion played by the user: Arp octave bass, chords, an Echo hook) and #15 Song #9 (2026-12-17, one Arp layer read off `songs/2026-12-17-song-9.mid`: held keys 1 2 4 5 3, pluck high, on DISCO/MONDAY; the page synth's `BEATS` takes 32-step beats since); a piece with `compact: true` (`save_song.py`'s default since 2026-11-11, the user's ask)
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
- `tools/gen_cat_sf2.py` + `tools/sounds/` (free recordings, see its README; the
  table `CATS` lists them): ROCK's program 19 was a cat (off the button since 2026-11-05, ROCK is dubstep; the file and entry stay), NEW AGE's 88 a deeper
  Siamese (2026-10-31; ~0.9 s at F3, a ~0.15 s blip at C6). `pc_synth.sh` builds `build-host/cat.sf2` and
  loads it after FluidR3; the last SoundFont loaded with a program wins, so only 19
  changes. Tuning: rendered through FluidSynth, within 1 cent at F3 to C6 of the
  meow's centre pitch (it glides, as a meow does). A low note plays slower and longer
  (F3 ~3 s, C6 ~0.5 s). The beat on SELECT is unchanged. FluidSynth refuses an SF2
  whose INFO strings have an odd length.
- `docs/live.html` + `tools/live_server.py` (2026-11-06, the user's ask): what the PC plays, live, at
  http://127.0.0.1:21929/ (started by `pc_synth.sh`, so it's up while the service runs). The server runs `aseqdump`
  on the "Chicco Piano" port and streams each message to the page (Server-Sent Events); the page draws a scrolling
  piano roll: keys white, loop layers in the LED strip's colours, chick copies faint, drum lanes, the metronome's bar
  lines, tempo and bar:beat from its clicks (else from the kicks). Sounds sent before the server started are unknown
  (no name on the chip). Tested from a recorded stream in headless Firefox (call `resize()` and `draw()` before the
  screenshot, or it catches an empty frame); not yet seen by the user.
- **32x8 matrix, a random visualizer** (2026-11-09, the user's idea, "like the old Windows Player"): the MAX7219
  board on D25/D26/D27 (VCC on VIN), mounted standing up: 8 across, 32 tall (the user; which end is up and where
  the IN header sits: not told yet). `docs/matrix-random.html` previews, upright, 8 music-reacting scenes (A Spectrum, B Ripples,
  C Starfield, D Fireworks, E Life, F Wave, G Plasma, H Rain), each with random settings re-rolled each time it comes
  up, and the rotation: a random scene every 4 bars on the bar line. The user picked D Fireworks alone (no rotation),
  2026-11-09: `fireworks.c` (pure, host-tested: a note on channels 1-6 launches a rocket in its pitch's column, higher
  notes fly higher, the next beat of the drum beat or metronome bursts it, else it bursts 0.6 s after topping out;
  gravity and burst size re-rolled every 4 bars; the bottom row counts the beat, all 8 dots on beat 1, two sparks up
  at each bar line, dark 2 s after the beat stops, the user's pick) shown by `dots.c` (own task on core 1, bit-banged like check 4,
  brightness 1, a frame sent only when it changed). `DOTS_IN_AT_TOP` / `DOTS_MIRROR` are guesses: the user hasn't
  said which end is up. In `docs/wiring.html`. Flashed; on SPI3 since `3090806` (bit-banged it kept core 1 35-45% busy).
- **8x8 LED matrix: gone** (2026-11-09, the user took it off the piano for good: too many wires). `ledmx.c` (two
  74HC595s on D25/D26/D27, 1 kHz timer), `viz.c` (the "Mix" picture: falling notes + beat count) and its test are in
  git at `007f8a5`; D25/D26/D27 are free again. `docs/matrix-ideas.html` (9 picture ideas) stays. Likely successor:
  the 32x8 MAX7219 board (Homebox, both passed `esp32-hw-checks` check 4 on 25/26/27, 2026-11-09), not decided.
- `docs/boombox-base.html`: the boom box knob base (2026-11-30), see Next step.
- `docs/how-scan-works.html`: animated explainer of the row-by-row scan and the ghost (local page).
- **Moving to the ESP32-S3 DevKitC-1** (2026-11-21, Homebox unit `cc:68:c7:97:ee:4c`, all self-tests pass; its XMC
  flash 20 70 18 needs the bootloader fix from `../esp32-hw-checks` s3-selftest; port `/dev/ttyACM0`, CH343). The
  wiring doc shows the S3 pins: screen SCL 4 SDA 5 CS 6 DC 7 RES 15, I2C SDA 10 SCL 11, knob 16/17/18, metronome pots
  1 (volume) and 2 (tempo) on ADC1, strip 38, dot matrix DIN 42 CLK 41 CS 40, VCC on 5Vin. Ported and flashed
  2026-11-21 (`efbe2c9`): MCP23017, both ADS1115s, WiFi, the cable link (CH343, the bridge's open doesn't reset it)
  all came up; core 0 ~45-48% idle (was ~60%); the user saw the matrix work. The pin names further down are still the
  DevKit's: read the wiring doc. So are `/dev/ttyUSB0` and "CP2102" in the Traps: now `/dev/ttyACM0`, CH343 (both
  `tools/serial_log.py` and `pc_synth.sh` default to it). **The matrix's 5 V needs the board's `IN-OUT` solder bridge
  closed** (closed 2026-11-21; open, 5Vin read 0.6 V and the matrix stayed dark with no error; Homebox has it). Open
  it again before any battery or supply feeds 5Vin. Spare S3s (two more in Homebox) ship with it open.
- `docs/wiring.html`: **the wiring doc**, every ESP32-S3 pin and what goes on it
  (local page, open in a browser; not published). Update it with every
  wiring change, in the same step as the wiring (2026-11-07 the matrix went onto the piano without it until the
  user asked "did you add the matrix in our wiring?"). 2026-10-22: the 16 toy lines on the MCP23017 (`EFn` → `Bn`,
  `ABn` → `An`), the 10 kΩ pull-ups gone, all keys checked by the user. Screen (TFT 1.69",
  HSPI: SCL D14, SDA D13, CS D15, RES D5, DC D4, BLK open) works, shows
  `ui.c` (sound, volume, octave, beat, loop, DEMO, PC link); the user checked
  it. Knob: CLK D18, DT D19, SW D23, + on 3V3. Pots (2026-11-09): metronome volume on D33 and tempo on VN (ADC1); beat, keys, filter, reverb on ADS1115 #2 (0x49) A0-A3; pluck, glide, release, tremolo on #1 (0x48) A0-A3, both on D21/D22; dot matrix DIN D25, CLK D26, CS D27, VCC on VIN; LED strip data on TX2 (GPIO17), V on 3V3. The amp is off the wiring doc (2026-11-04, not used; it was planned on D26/D25/D27).
- The BLE-MIDI version (NimBLE, `ble_midi.c`) is in git at `923500c`.
- **The four checks** (from mukklet, `FIRMWARE_PLAYBOOK.md`): `tools/test.sh`
  (host tests in `test/`, gcc + ASan/UBSan, Unity from `$IDF_PATH`),
  `tools/format.sh --check`, `tools/lint.sh` (clang-tidy, its own
  `build/clang` tree), `tools/size_check.sh` (33% flash free, 2026-11-04). Format and lint only see git-tracked files: `git add` new
  ones first. **Source `~/esp/esp-idf/export.sh` in the same shell first**: without `$IDF_PATH` test.sh and lint.sh
  exit 1 with no failing test named (2026-11-08 a commit went out on "test 1 / lint 1" read too late; rerun in an
  exported shell, both 0). `tools/test.sh` runs one binary per test file and exits 1 on any
  failure: judge it by its exit code, not `| tail` (2026-10-25/26 a `tail` showed
  the last file's OK and hid two `test_matrix` failures until CI caught them;
  the matrix tests use the real `matrix_diodes`, so changing it can break them).
  `.github/workflows/ci.yml` runs them on every push to
  https://github.com/Grigoriym/esp32-piano (public since 2026-10-22, like the
  siblings). First run green 2026-10-13. `tools/piano_bridge.c` is formatted, not
  linted or tested. Right after a push, `gh run list -L1` still shows the
  previous run for a few seconds: wait until the new commit's run is listed
  before `gh run watch`.
- Firmware: ESP-IDF in C, like the siblings. No Arduino.

### Traps found here
- **A pot that reads the same jumpy mid-range (~30) at both ends of its turn = its ADC pin is floating** (2026-12-14,
  metronome volume on GPIO1: 1400 changes in minutes, 28-36 fully left and fully right). The wire beeped and the pot
  gave 0-3.3 V across its track; a resolder of that knob's joint fixed it. Turn the knob to each end and watch the log
  before suspecting noise.
- **The Check screen** (2026-12-16, sixth knob screen, one turn left from the first): every pot's level, the boom box's
  controls, the last press and knob move, and `MCP` / `ADS1` / `ADS2` ok or FAIL; what just changed is yellow. Look there first
  when "something is off". Same day it showed both faults below again: no I2C chip answering (a wire at the ESP, after the
  screen holder work; the scan pass grew to ~23 ms of I2C timeouts, `SCAN stalled 25 ms` every pass) and `click` following
  `glide` (its wire loose again); the user fixed both.
- **Print files: run the `enclosure-preprint-review` skill before handing over STLs** (2026-12-16: skipped for the
  screen holder; the frame's two lower M2 holes sat under its knuckles, no way in for the screw, found by the user
  after printing; the skill's tool-access check covers exactly that). Each build page also gets numbered steps with a
  picture each (`enclosure/screen/holder_steps.scad` renders them).
- **Nothing on I2C answers (MCP23017 and both ADS1115s) = a shared-bus wire, not a module** (2026-12-14, after moving
  the MCP23017 into the piano): unplugging the piano's 4-wire lead changed nothing, so the fault was at the ESP side;
  the user fixed a wire there. Unplug the newest branch first to split the bus.
- **Matrix reacts but no sound = check the audio sink first** (2026-11-09): the synth got every note, PipeWire sent
  FluidSynth to the G733 headset (the default sink) and that sink wasn't running. `pw-top -b -n 2` (FluidSynth's sink at
  rate 0 = nothing plays), `pw-link -l | grep -A2 -i fluid`, then `timeout 20 aseqdump -p 128:0` for what arrives.
- **Page animations: test in Brave, or fake an early first frame** (2026-11-09): Chromium's first
  `requestAnimationFrame` time can be before a `performance.now()` taken at load; the matrix pages computed step -1,
  crashed on `PLAN[-1]` and never asked for another frame (one still picture, new on every reload). Firefox headless
  passed. Now `now = Math.max(now, t0)` and the next frame is requested first. A node run of the page script with a
  stubbed DOM and a first frame 8 ms early reproduced it.
- **An NRPN goes out whole every time** (2026-11-09): FluidSynth resets its NRPN generator selection after each data
  entry, so a 38/6 without 99/98 sets generator 0 (sample start). `3090806` cached 99/98 on the live channels: the filter
  did nothing and the reverb's upper range silenced the keys (rendered: rms 2720 -> 1). Cache removed; the flood it
  was meant to cut is back (the bridge no longer freezes on it).
- **An effect pot turned fast froze the song** (2026-11-09, wobble to max): each step of an NRPN pot is 20 messages
  (keys + DEMO channels, copied to the 3 chick channels), every 30 ms while turning, each twice over WiFi; the WiFi
  queue fell over 1 s behind, and the bridge took each late WiFi packet for a toy restart (offset > 1 s) and dropped
  its clock sync, 806 times in 13 s, so the beat and loop froze. The bridge now resets only when the toy's clock goes
  back over 10 s (a real restart). The flood itself is still there (core 0 up to 91%, `SCAN stalled` ~1300 times);
  the dot matrix task added ~35-45% on core 1 (was 2-5%).
- **Settings sent before FluidSynth was routed were lost** (2026-11-08, the user: layers sounded wetter than played):
  the bridge said HELLO ~1 s before `pc_synth.sh` connected it to the synth, the toy's link-up burst (reverb, filter,
  bend range, programs) went nowhere, so live keys played with the preset's reverb and each new layer with the pot's
  +100%. The bridge now holds HELLO until a `FLUID` client reads its port and for its first 3.5 s (the toy resends only
  after 3 s without HELLO). Check after a service start: the journal's `synth connected: saying HELLO` comes after
  `toy ... -> synth`, and the toy log shows `reverb N` after it.
- **A burst of MIDI over WiFi lost its tail** (2026-11-08, the cable garbled so WiFi carried all): RESET's ~40
  messages x 2 copies filled lwIP's buffers, `sendto` failed (ENOMEM, unchecked) and the last ones never arrived, Hold's
  pedal-up among them (notes rang on after RESET; seen in `aseqdump`). The WiFi sender now retries 1 ms apart, up to 20
  times, and logs `WiFi send failed`. Checked with the cable up only; over WiFi alone not yet.
- **The cable can come up garbled**: 2026-11-04 the bridge read only junk (mostly 0xF8)
  for a whole session, so everything went over WiFi (`playing what comes over WiFi`,
  never `the cable`) and WiFi stalls made the hiccups. A reset of the board (a pyserial
  open) and a service restart fixed it; cause unknown. Again 2026-11-04 ~21:00: the bridge
  logged `cable: gone`, ~3 min later the cable reopened while the board restarted, and it
  read junk until a `systemctl --user restart chicco-piano` (no board reset needed). Again 2026-11-08 (junk from the
  service start, WiFi carried everything and lost RESET's tail, see the burst trap); a flash + service start fixed it. Check
  `build-host/toy-serial.log` is readable text.
- **The service holds the toy's serial port (exclusive) since 2026-11-03: stop it to
  flash or capture** (`systemctl --user stop chicco-piano`, then start it again).
  esptool then fails with a busy port instead of garbage. The bridge opens the port
  without resetting the board (RTS dropped before DTR; pyserial resets it). The
  console is at 921600: `tools/serial_log.py` reads at that rate, the ROM's `rst:`
  lines (115200) come out garbled, so the app prints `reset reason: N` itself.
- **This PC runs ufw, which drops UDP that isn't a reply.** The toy must
  answer from the port the HELLO went to (21928); sending from a second socket
  (another source port) made every packet vanish with no error on either side.
- **A recording plays back wrong: `tools/loop_check.py record`** (run it in the background without `| tail`: a tail cut
  off the per-take header lines, 2026-12-16; to end it early `pgrep -f 'arecordmid[i]' | xargs kill -INT`, it then checks
  what it has; an `arecordmidi` started with `( ... &)` inside a Bash call left an empty file: run it in the foreground
  under `timeout -s INT`. When the user already hears the fault, capture ~20 s of the loop playing, not minutes) (2026-11-08, the user: "sometimes I have problems
  with recordings and you cannot find a problem"). Start it, the user records and lets it play 3 passes, Ctrl+C or
  the timeout; it lists each note of the take that is missing, moved, cut short, longer or extra in each pass
  (`tools/loop_check.py <capture.mid>` checks a saved capture). It reads the toy's marks on channel 16 (`main.c`:
  CC 118 = what the looper did * 8 + layers, CC 119 = a pass start at its own time; FluidSynth ignores them), so a
  capture from before 2026-11-08 has none. A take is checked in the passes before the next take starts. The same
  comparison runs in the host tests: `test_take.c` plays a real take (Echo + Octave, held notes, 130 bpm) through
  fx -> take -> looper and checks 3 passes; it failed on the 350 ms bug. Add a test case there for each new
  recording bug, from its capture.
- **Saving a song: the `save-song` skill** (`.claude/skills/save-song/`, 2026-11-10, the user's ask): copy the log,
  capture, `tools/save_song.py <capture.mid> <log copy>` drafts the piece with each layer's `program`, `octave`,
  `chicks` and knob levels (`fx`), which the riffs page shows as tiles and `render_riffs.py` plays. The toy logs
  `LAYER N: program P, octave O, chicks ...` when a layer is added (main.c `log_layer`), next to `layer N keeps ...`.
- **What the user played: capture it, don't guess it.** 2026-11-06 a riff given as key names got a guessed
  rhythm, wrong ("mine is different"); `arecordmidi` while the user played, then `tools/midi_dump.py`, read it
  right first time (notes against the metronome's beat-1 clicks, 16ths from its tempo). Same for saving a loop:
  capture a few passes of it playing. **"Save my song" means a riffs-page piece** (the user, 2026-11-06: a `.mid` in
  `songs/` alone isn't something to reproduce from). What the capture lacks is in `build-host/toy-serial.log`: each
  layer's sound (`MIDI  program N`), its fader/filter/reverb (`layer N keeps keys K, filter F, reverb R`), and which key
  made each note (`DOWN  key k` followed by `MIDI  note on n`; in EDM mode the note alone doesn't give the key or the
  octave). Line a layer up against the pass start (layer 1's first note) and check it against the beat-1 clicks too:
  2026-11-06 they differed by 86 ms (a style switch had moved the beat). **A service restart (and so every flash)
  truncates `toy-serial.log`**: 2026-11-08 Song #2's style button and layer programs were gone that way and had to
  be assumed; copy the log before restarting if a loop may be saved. **Flashing erases the loop on the toy**
  (RAM only): capture it first if the user may want it.
- **Key tests: serial for what the grid reads, the PC side for what plays.**
  The user checks by ear: start the service before asking for presses
  (2026-10-25: a serial capture ran while the user waited for sound, and caught
  only stray buttons).
  Every serial capture resets the board (CP2102 auto-reset) and may start with
  stale `rst:` lines. `~/.espressif/python_env/idf*_env/bin/python
  tools/serial_log.py <s> "DOWN|UP |GHOST"` (from mukklet, port `/dev/ttyUSB0`,
  run in the background, the user presses after ~5 s) prints every debounced
  change with its crossing (`key 5 (EF4+AB0)`), **before** the ghost hold-back:
  a key missing there was never read (contact), a key there but silent was held
  back (ghost). It prints only at the end; SIGTERM ends it early and keeps the
  output (2026-10-22). What was sent: `aseqdump` subscribed to "Chicco Piano",
  through `stdbuf -oL` when written to a file (block-buffered otherwise, lost
  on kill).
- **Which pad is which key: bridge its two combs with a metal tip** during a
  serial capture (USB on, toy batteries out, 3.3 V only): the log names the
  key. Found key 5 that way (2026-10-22); key 1 is at the end away from
  `9105B` (`docs/MATRIX.md`).
  aseqdump shows order, not timing. Timing as the PC gets it: `timeout -s INT 40
  arecordmidi -p 128:0 -b 60 -t 1000 out.mid` (1 tick = 1 ms), then the drum
  note-ons' distance from the step grid (2026-11-03; a style switch mid-capture
  changes the tempo, cut it off before fitting).
- **A whole row or column of keys dead = check that line's jumper first.**
  2026-10-13: keys 25–32 silent, D25 (`AB3`) had come off the breadboard.
  Check it by continuity from the DevKit pin to the slot pad while wiggling
  the wire.
- **Chord tests: `aseqdump` alone, no serial capture.** It doesn't reset the
  board, and on 2026-10-25 the serial capture returned stale presses nobody
  made while aseqdump was right. Notes → key numbers at the default octave
  (key = note − 52): `timeout 60 stdbuf -oL aseqdump -p "Chicco Piano" |
  awk '/Note/{for(i=1;i<=NF;i++)if($i=="note")n=$(i+1);gsub(",","",n);printf
  "%s%d ",($3=="on"?"+":"-"),n-52}'` (background, the user presses at once).
  A fake key shows as a `+k -k` pair inside a chord.
- **Open back shell = flaky chords**: 2026-10-25, 7+8+16 dropped keys in and
  out with the key board hanging free; with the back panel closed it played
  clean 14 times out of 14. Test chords with the back closed.
- **After handling the key board, recheck every key**: 2026-10-25 the 4-wire
  ribbon's wire 4 (`AB3`, keys 25–32) came off its key-board solder point,
  then key 5 went silent: its diode had come loose (the user resoldered both).
- **Keys that need a hard press (14, 21, 23, 30 on 2026-10-13) are the key
  board's seating, not the contacts or the firmware.** Pressed, they read
  510–570 Ω across their DevKit pins (key 13, which works, the same), open at
  rest; a hard press always registers. The user moved the board and it
  changed. After the user reseated it, all 32 played with a normal press
  (2026-10-13); key 20 still felt a bit off but registered. 2026-10-22: key
  14 plays alone, with 5 or with 8, but with 5+8 held only on a very hard
  press (serial log: no DOWN at all). Nothing electrical joins them, so it's
  the seating again; reseat when the toy is open next.
- **Three keys on corners of a grid rectangle never play together** (no
  diodes: 5+8+13 lights 16 too, `matrix.c` holds both back). Key 5 has a
  diode since 2026-10-23: 5+8+13 no longer lights 16 (serial log). Other rectangles still ghost. By design;
  the cheat sheet's chord voicings avoid it.
- **A whole column reads "always pressed" (every key on it DOWN at boot) =
  its pull-up goes to GND, not 3V3.** (The setup before the MCP23017.) 2026-10-21: `EF0`–`EF3` on D34-VN, the
  breadboard's + rail was tied to GND; D34 read 0 V. Measure the pin against
  the DevKit's own GND pin, not a rail (a rail can be split or miswired).
- **Screen with CS on GND and RES on 3V3: backlight only, no picture**
  (2026-10-21, SPI mode 0, wiring checked by continuity). With CS on D15 and
  RES on D5, as on mukklet, it works. Untried: CS on GND with SPI mode 3
  (what CS-less ST7789 boards usually need). Not needed since the MCP23017
  freed the pins (2026-10-22).
- **Diode mode reads the black bars too**: at the meter's test current a
  ~300 Ω bar adds ~0.3 V, so a path reading "two diodes" may be one diode plus
  bars. The chip's real current is tiny, so the decisive check is a chord by
  ear (a fake key that should be blocked). 2026-10-26: key 24 → key 8's 1.209 V
  was one diode (0.614 V across its legs) plus 590 Ω of bars, not two diodes as
  noted the day before. **Bars or diode: read Ω both ways** (same value both ways
  = only bars; a diode reads OL one way). Same few hundred mV both ways in diode
  mode means the same.
- **The small holes in the key board are cut factory links**, not vias: a short
  line between two lines with a hole drilled through it (likely the plating bus,
  inference). Dead spots: don't probe or solder there.
- **A new `ui_state_t` field also goes in `screen.c`'s `same()`**, or the screen redraws it only
  when something else changes (2026-11-06: the metronome header waited for key presses; the user caught it,
  no host test can: `screen.c` isn't host-built).
- **Check a MIDI message on FluidSynth by rendering before building on it** (`fluidsynth -ni -F out.wav ...`
  + a level/centroid measurement): 2026-11-06 that showed CC74 does nothing and CC91 is inaudible here before any
  firmware used them. **Also when only the way messages are sent changes** (skipping, caching, reordering):
  2026-11-09 `3090806` cut repeated NRPN registers to save CPU, unrendered, and broke every effect pot (the NRPN trap
  above); the user found it by ear the next session, a 4-line render showed it in a minute.
  **Render with the user's own notes (a capture), not one held note**: 2026-11-10 Attack passed a render of 2.5 s
  notes, then on the toy the user's short stabs heard nothing on the pot's low half and went silent at its top.
  **Measure an effect with the beat out**: TECHNO's 16th hats tick at ~8.7 Hz, inside a tremolo's band; measured with
  them, a clip with and without tremolo read the same, and a per-note metric with Echo left out wrongly said short
  notes hide the tremolo (told to the user, then disproved: the capture's own notes, Echo in, 16% -> 75% of the level
  motion at 6-10 Hz). **FluidSynth glides (CC65) only between overlapping notes by default**: `tools/fluidsynth.cmd`.
- **Every button is live**: a press of VOLUME− (or a style button) during a
  test can make the toy go quiet. RESET restores the defaults.
- **A bad `cat.sf2` fails silently**: `pc_synth.sh` throws FluidSynth's output away and
  the program falls back to FluidR3's (19 = organ). 2026-10-31 that happened with an odd
  INFO string; what caught it was comparing renders of the program with and without the
  file. To see the error: `fluidsynth -ni -F out.wav <FluidR3> build-host/cat.sf2 x.mid`.
  Measuring a meow's pitch: scale the window and the search range with the note; a
  fixed window read a correctly tuned note 58 cents off, and F3 as its third harmonic.
- **Testing the pages from here:** the Chrome extension needs Brave open and refuses
  `file://` (serve `docs/` on 127.0.0.1); `brave-browser --headless` hangs here even on
  about:blank; `firefox --headless --screenshot` worked until 2026-11-05, when it hung twice
  (also with its own `--profile`; the user's Firefox may have been open); on 2026-11-06 it worked again with
  `--profile <scratchpad dir> --no-remote` (~10 s a shot). 2026-12-16 a reused profile dir gave no PNG at all, a fresh empty one worked: `rm -rf` and recreate it per shot. 2026-11-11 it wrote the PNG but never exited: run it under `timeout 40`, ignore
  the exit code 144, read the PNG. One section of a long page: shoot a copy with a `display:none` rule for the rest. It shoots right after load: for a canvas page, feed it data
  and call its resize and draw synchronously first, or it catches an empty frame. `docs/live.html` was checked that
  way with a recorded event stream replayed into a copy of the page. A copy of the page with a
  test script appended can POST its results to a small local server. Cheap check that always
  works: extract the `<script>` and `node --check` it.
- **Flashing failed once on each of the last 3 flashes, 2026-10-31** (`No serial data
  received`, `Serial data stream stopped`); each retry ended in `Done`. Cause unknown,
  the cable or USB connection not checked. Read the `Done`, it isn't a given here.
  2026-11-06 it failed twice in a row (`Serial data stream stopped`, then `The chip stopped responding`);
  `idf.py -p /dev/ttyUSB0 -b 115200 flash` worked first time. Later that day 2 of 6 flashes at 115200 failed too
  (`FAILED: CMakeFiles/flash.util`, once mid-write with the board still booting the new hash); a second
  `flash` ended in `Done` each time.
- esptool prints `Detected crystal freq 15.44 MHz ... Unsupported crystal`
  on this DevKit; flashing and boot work regardless.
- FluidSynth fed `noteon` commands on stdin stayed silent; a small `.mid`
  file played. Audio output: the G733 headset was the default; on 2026-10-13 PipeWire
  played through the onboard `analog-stereo` sink.
- **FluidSynth's `audio.period-size` sets the whole desktop's PipeWire
  quantum** (the graph runs at the smallest any client asks). At 64 the sink
  ran at 64 samples and all desktop audio (the music player too) crackled under
  CPU load, 174 xruns 5 min after boot (2026-10-24, found by the system
  session). Now 256 (`pw-top` shows the sink at 256 while it runs). Don't go
  back below 256; if latency matters, try 128 and check `pw-top`'s ERR column.

## Milestones
0. **Teardown and map** (no changes to the toy). Does it work as bought?
   Open it; photos of both sides of every board into `docs/teardown/`.
   Find: the sound chip, the key contacts (rubber domes on PCB pads? a
   membrane?), how keys and buttons reach the chip (connector, ribbon, how
   many lines), diodes or not, the battery wiring and on/off switch, the
   speaker (impedance printed on it?). Write the matrix map to
   `docs/MATRIX.md` (line → keys), add the physical facts to the toy's
   Homebox entry.
1. **Decide with the user**: direction A, B or both; keep the sound chip as
   a fallback or remove it; how the ESP32 reaches the matrix (cut the
   lines from the chip, or lift the connector); power (toy's batteries
   through a regulator, or USB).
2. **Key scan on the breadboard**: the ESP32 scans the matrix and prints
   key down/up events over serial. Every key and button verified, chords
   included (ghosting check).
3. **Sound / MIDI**: whichever direction was chosen. Direction A done
   2026-10-13 (MVP: every key and button over WiFi to FluidSynth).
4. **Inside the toy**: power, mounting, the case closed, the battery life
   checked.

## Decisions
- 2026-10-11: the sound chip goes out of the loop. Its upright daughterboard
  on the main board gets desoldered and kept (bagged, can go back in); the
  ESP32 drives the key and button lines itself at 3.3 V. Reason: the chip
  runs straight from the batteries (VDD = battery voltage) and stops working
  at 3 V, so listening in on it would need dividers on every line.
  Direction A / B (MIDI or own synth) is still open.
- 2026-10-12: direction A first (BLE-MIDI to a synth on the PC), B (own
  synth) after A works. FluidSynth + `FluidR3_GM.sf2` installed.
- 2026-10-13: WiFi instead of Bluetooth (the user's call). BLE dropped the
  link now and then and every reset popped up connect/disconnect
  notifications (blueman's ConnectionNotifier); the siblings use WiFi and
  never had that. Custom UDP + a PC bridge rather than RTP-MIDI: no extra
  package, and the bridge gives a fixed ALSA port.
- 2026-10-17: milestone 4 started. Direction B too: the toy's own speaker
  (8 Ω 1 W) on the free I2S amp module. Every comfortable GPIO is taken by
  the scan, so `EF` columns move to input-only pins (external 10 kΩ
  pull-ups to 3V3), freeing outputs for I2S. Done 2026-10-21 with 4 columns
  (D34/D35/VP/VN); the freed pins went to the screen, see 2026-10-21.
  Power: NiMH AAs in the toy's own battery box (cleaned, no corrosion),
  charged outside; LiPo + charger module kept as a later option.
  Supply: one fixed-5 V buck-boost (4 NiMH run from ~5.8 V fresh to ~4.0 V,
  across 5 V; the amp takes 3.3-5 V) feeding the ESP32's VIN/5V and the
  amp's VCC. Board in the toy: the DevKit already in use is allowed, the
  ESP32 mini isn't required (the user, 2026-10-17).
  Printing, if needed: mukklet's `enclosure/` and the
  `enclosure-preprint-review` skill (`../agentic-grappim/skills/`).
- 2026-10-21: a screen (the user's idea): the free TFT 1.69" (the bigger one,
  as on mukklet, not the 0.96" OLED), showing sound, volume, octave, beat,
  loop, DEMO and the PC link. It took 5 pins (SCL/SDA/DC/CS/RES), so the amp
  has only D2 left and needs a pin decision first: CS on GND with SPI mode 3
  (untried, frees D15/D5) or an MCP23017 (the 16 key lines over I2C: 4 wires
  to the slot instead of 17, frees 16 pins; ~3-4 ms scan instead of 2; not
  in Homebox, a purchase). Battery and audio postponed (the user).
- 2026-10-22: the MCP23017 it is (the user ordered one). SPI mode 3 with CS
  on GND not tried. When it arrives: Homebox entry and an `esp32-hw-checks`
  test first (new module), then the key lines move to it. Done 2026-10-22:
  the check found it at 0x20 with all 16 inputs high (on the DevKit, not the
  WROVER), then every key played through it.
- 2026-10-22: WALTZ is the Balkan button (the user's pick): accordion, beat
  `BALKAN` (čoček 2/4, 126 bpm, tempo by guess, not yet judged by ear). RESET
  and boot give full volume (127), the user's ask.
- 2026-11-03: the PC stays the sound source (the user, asked about an on-chip synth to
  kill WiFi hiccups). Fix the link instead: the code keeps both WiFi and the USB cable
  (the user: "we should be able to use both"), the cable is the one in use.
- 2026-11-03: the user can't play piano and wants to make simple electronic music
  (loops, layers, a song), not learn piano: `docs/learn-piano.html` went, the riffs
  page took its place. Making parts easier (a quantizing looper, an on-the-beat bass)
  was declined: "no need to make it easier"; timing feedback on the screen was wanted.
- 2026-10-30: the ESP32 and screen go in a separate printed box, not inside the
  toy (replaces that part of the 2026-10-17 plan). The wires leave through a hole
  that's already in the toy's back, can be widened (the user). They're soldered,
  ~13 cm, to a temporary custom board with female pins; length can change. Base: mukklet's case v2
  (`../esp32-mukklet/enclosure/`, same TFT; it took two prints, its lessons are
  in the model). A KY-040 knob changes screens, as on the siblings (the user):
  wired 2026-10-30 on CLK D18, DT D19, SW D23 (mukklet's D25/D27 are the amp's
  here). Turning switches Status / Play (`ui.c`; `chord.c` names the held keys,
  host-tested); a press is only logged. The rest is a draft the user wants kept
  loose ("we can always edit"): `enclosure/README.md` and `enclosure/enclosure.scad`
  (MCP23017 at the toy, 4 wires to the box, the free ESP32 mini, amp left out).

## Next step
**A song's Drive (2026-12-17, the user: "drive isn't saved")**: the Drive knob is on the whole mix, so it is the song's
`drive` (riffs piece field), not a layer's: `save_song.py` takes the log's last `drive N`, the page shows it as a chip and in
Start/Set up, `render_riffs.py` applies tone.py's own `drive_params` with ffmpeg `aeval` tanh (input scaled to the live gain
0.4). #15-#17 got theirs from the service journal (26, 30, 34). TONE isn't saved yet.
**The riffs page shows all 10 knobs in the plate's 3-4-3 layout** (each layer's panel and the compact row; `PLATE` in its
script), the user: "we have a structure, why do you make stuff up", "all pots should be visible". Beat, Drive, Metro tempo
are song-wide (`beat_level`, `drive`, `metro_tempo`; `save_song.py` reads the log's last `POT beat|metro tempo`); songs
saved before show "not saved" for Beat and Metro tempo.
**Chicks 2, 5, 6, 7 = Chord, Pump, Gate, Sub (2026-12-17, the user's picks; every chick is a switch now)**: Hold,
Rise, Tape, Stutter are gone (older notes and songs still name them). Chord: the key + A minor's 3rd and 5th (`fx_chord`,
a major triad off the scale); Sub: the root an octave down; Gate: held keys sound only the first half of each 16th
(a press in the closed half waits for the next open); Pump: CC11 on KEY_CH = Keys knob x `fx_pump_level` (20% on each
beat, back by 70% of it), every 25 ms when it changes; off sends the Keys knob's CC11 again. A layer closed with Pump on
keeps pumping (`looper.pump` bit, `layers_pump` in main.c sends CC11 = `looper.keys[l]` x the pump level at the loop's
time, 150 ms ahead; the looper skips that layer's recorded Keys moves and only updates `looper.keys`). Chord, Gate,
Sub are notes on KEY_CH, so a layer records them (`save_song` then shows their notes as keys). Screen letters
`E C O A  P G S W`. Not rendered first: Pump's CC11 steps every 25 ms could zipper; judge by ear.
**FluidSynth gain 1.0 -> 0.4 (2026-12-17, night)**: the user heard a rasp on held chords (DISCO, 3 layers, reverb 97,
release 93): a 26 s `pw-record` of `chicco_tone_out` had 13,434 samples at full scale, RMS -7 dB; in f32 the peak was
+6.3 dB over full scale. -8 dB of gain puts it at ~-1.7 dB. Not yet confirmed by ear (the VOLUME slider was at 0).
Measure clipping with `pw-record --format f32 --target chicco_tone_out` + `ffmpeg -af astats` (s16 hides the overshoot).
An offline re-render of a mid-session capture is no use for levels: it lacks the programs and CC7 sent before it.
`save_song.py` fix: a press is paired only with a note that key plays (loop playback notes are logged during a take
too; chords came out 17+19+19).
**DISCO = MONDAY (2026-12-17, night)**, "Eighties" on screen: the user wanted something like Blue Monday's drum machine
instead of hard groove; pick A of three (`build-host/audition/monday/`). A 32-step (2-bar) pattern: `steps` is the
pattern, `rhythm_bar_steps()` the bar (4 beats) for the looper, groove, metronome and dots.
**2026-12-17 (night): VOLUME +/- = Metro volume** (`KEYMAP_METRO_LOUDER/QUIETER`, `mixer_click_step`, 8 steps,
the header shows `Metro volume N%` 1.5 s); **the knob on GPIO2 (bottom row, middle) = Drive, GPIO1 (last) = Metro tempo**
(the user's swap, firmware only). Drive: CC 116 on channel 16 -> `tools/tone.py` -> a tanh built from PipeWire 1.0's
builtins in `tools/tone.conf` (1 - 2/(exp(2gx)+1); 1.0.5 has no sqrt/tanh, no LADSPA installed), dry/wet mix, on the
whole PC mix (beat included: FluidSynth has no distortion). Checked with a test tone through a copy of the chain: clean at
0, strong odd harmonics at the top. Not yet heard by the user.
**Control names (2026-12-17, the user's ask: "click" and "metro" told them nothing): one set, used everywhere** (cheat
sheet's new Names section, Check screen, `POT` log lines, replies): knobs Beat, Keys, Filter, Reverb, Pluck, Glide,
Release, Tremolo, Metro tempo, Metro volume; boom box VOLUME slider, TONE slider, TAPE/RADIO switch, Screen knob (the
KY-040). Header says `Metronome N bpm`. Older notes here still say click/metro/pot N: read them as these.
**2026-12-17 (later): every style button is EDM mode now** (keys in A minor, synth, EDM kit; `k->edm` set by a
style button, cleared by RESET, so after RESET the keys are the chromatic piano again; the cat, accordion, marimba,
electric piano and the soft ride, Balkan, samba, blues beats left the buttons). New beats (from the audition, all 5
assigned for the user to try): DISCO = HARD (hard groove 140), MARCH = INDUSTRIAL 150, WALTZ = BROKEN (toms) 132,
SAMBA = DETROIT (cowbell) 128, BLUES = MINIMAL 125 (SELECT's beat before any button). D dub techno 118 left out. Riffs
#1 moved to SLOW ROCK/TECHNO 130 (the EDM beat is gone from the firmware; the page synth's `BEATS.EDM` stays).
Not yet tried by the user.
**2026-12-17 (late):** MARCH's breakbeat + saw lead moved to **NEW AGE** (`EDM_STYLE_2` 2; the cat + soft ride beat sit
on MARCH until a new beat goes there; riffs #2 on NEW AGE). DISCO gets a new techno-family beat too (the user: SLOW ROCK
and DISCO were nearly the same; keep SLOW ROCK). Audition waiting for the user's pick:
`build-host/audition/techno/` (A hard groove 140, B minimal 125, C Detroit cowbell 128, D dub techno 118, E broken toms
132, F industrial 150; patterns in the scratch script, only EDM-kit sounds: 36 39 42 46 38 45 48 49 51 54 56 75). Song #1
is on DISCO: move it to SLOW ROCK when DISCO changes. The Status screen shows `Button` (last style button) and plain
words (`Synth`, `Dubstep bass`, `Cat`; beats `rhythm_title`: Techno, Breakbeat, ...), the user's ask: "Saw lead, Am"
and "BREAKS" told them nothing.
**State 2026-12-17 (next session starts here):** the Hercules DJ desk works (layout below, the user tried beat, RECORD,
layer 1's fader, a mute pad, the jog), the boom box's VOLUME is the master (metronome included) and TONE a DJ filter on
the PC, both sliders straightened, a Spectrum knob screen, a take holds 2048 events (the real "eaten up" layer cause),
riffs #12 Song #6 (3 layers) and #13 Song #7 (growl, 1 layer) saved. **Next, the user's topic: learn how DJs use a
two-deck controller** (two tracks, mixing and switching between them: the user doesn't know yet how people use one)
**and what that could mean for the piano**: explain it simply first (a local page if it gets visual), then propose.
Open from today: the TAPE/RADIO switch has no job (my "mute the whole loop" idea wasn't understood twice); the cheat
sheet (`docs/cheatsheet.html`) doesn't have the desk, the boom box sliders or the Spectrum screen yet; DEMO's channel
(MIDI 2) is not under the master volume (`send_volume` skips it, seen, not fixed); the desk's LEDs are dark (it has an
OUT endpoint 0x03, not tried); the desk's CUE, SYNC, right pad 2, BASS knobs and crossfader not tried by the user.
**State 2026-12-16 (next session starts here):** the screen holder is printed and assembled on the piano (frame
reprinted), the screen draws landscape and upright, a Check screen shows every control (Groove screen removed), loop
fixes flashed (Echo recorded over held notes; a phrase over the loop's end wraps or grows the loop): the last one, a
layer longer than the loop growing it, flashed `2c22831`, **not yet tried by the user**. **The Hercules DJ Control MP3 e2 is the piano's mixing desk since 2026-12-17** (buttons have symbols, not words: PLAY is ▶‖; name them that way, the user didn't find "PLAY") (`main/desk.c`, the map in `desk.h`; the bridge reads it with libusb on endpoint 0x82, 3-byte MIDI messages as in Mixxx's `Hercules-mp3e2-compat.js`, and writes `DESK ss dd dd` lines down the cable; `midi_link.c` queues them, `main.c` `desk_poll`). Tried by the user one step at a time, all worked: right pad 1 = beat, PLAY (▶‖, either side) = RECORD, left volume fader = layer 1's level (CC7 under the master), left pad 1 = mute at the bar, jog = bend on the live keys. Not tried yet: CUE, SYNC, right pad 2, the bass knobs, the crossfader. Tempo on the jogs left out: a recorded loop's length is fixed. Free: pads 5-8, right pads 3-8, the mid/high knobs, the pitch encoders, the desk's LEDs. The planning notes before it: the PC bridge reads it and passes its controls
down the USB cable to the toy, which acts on them like its own knobs. Proposed mapping (not agreed in detail): its
faders/knobs as one fader per loop layer, its 8 pads as layer mutes, the crossfader between two groups of layers, the
jog wheels for tempo. Facts (2026-12-07 session, tested): USB `06f8:b105`, **not a MIDI device on Linux** (`aconnect`
/ `amidi` list nothing): its own protocol, read raw from bulk endpoint `0x82` with libusb (a reader was written in a
scratchpad then, not kept); the user's account can open it; Mixxx 2.4 maps it (the user tested both decks). The link
today only carries HELLO from the PC to the toy: that direction needs adding first. Not in Homebox (offered).
Before that: **State 2026-12-15: the screen holder's test print 1 (the bar on two posts,
`enclosure/screen/plate_test.scad`) fits on the piano: the red plate's two screws bite and hold in its 2.4 holes, the
bar sits level (the user). The screen's brass standoffs are M2 (S10 53 x S11 30 apart, 3.06 across flats); the
frame is a plate behind the board, M2 machine screws through it into the standoffs' tips, the screen untouched (an M2
socket-head set, 4-16 mm + nuts, arrived 2026-12-16; the user had only M2 self-tappers, which would
ruin the brass thread). S14 (2026-12-16): an M2 turns 2.52 into a standoff's tip (a 4 mm screw stops 1.48 short). Print 2 drawn 2026-12-16, not printed: `enclosure/screen/holder.scad` (bar 6 thick with 2 inserts, a cradle with two towers, a frame on the standoffs with a knuckle and M3 insert under each end, pivots below the screen so the cable bends back freely) (`docs/screen-holder.html`,
everything measured is there: S1-S9 the screen, P1-P8 the red plate and its screws).** The MCP23017 is inside the piano
now (stuck flat in the back shell, the 16 lines soldered to it, the toy's `VSS` wire on its `GND`), 4 wires out
(3V3, GND, SDA, SCL); keys play through it. Temporary wiring in the boom box, without screen, 32x8 matrix and LED
strip; the firmware runs fine without them. Keys, SELECT, MCP23017 and both ADS1115s work, all 10 pots read. The
plate's knobs (rows 3-4-3, each row from the left, the user turned them in that order): row 1 beat, keys, filter; row 2
reverb, pluck, glide, release; row 3 tremolo, metronome tempo (`metro`), metronome volume (`click`). KY-040 wired since 2026-12-16 (16/17/18), turns and presses read. The metronome volume pot (`click`) drifted at rest (119-127, then 29-42 ~100 changes a second, the same at both ends:
GPIO1 floating); fixed 2026-12-14 by resoldering a joint on that knob, still for 10 s at 127 and at 51 after. After the
MCP23017 went into the piano, nothing on I2C answered (MCP and both ADS1115s, also with the piano unplugged): a wire at
the ESP side, fixed by the user (which one: not said); the keys play through the module in the piano. Fixed on the way: the pots' GND jumper was loose (all pots, ADS #1 and the knob dead; a pot read 3.1 V then 0),
and both ADS1115s had ADDR on 3V3 (both at 0x49, none at 0x48): #1's ADDR is empty again.
**WiFi off since 2026-12-14** (`USE_WIFI 0` in `main.c`, the user's ask: the chip ran warm idle): MIDI over the
cable only, no mDNS/UDP; core 0 40% idle (was 47%). Set it to 1 to bring WiFi back. Not yet judged: is it cooler.
**Screen: the Waveshare 2" (ST7789VW, 240x320) since 2026-12-14**, same pins as the 1.69", BL on 3V3; the 280-row
screens centred, 20 black rows above and below (`display.c` clears the panel's RAM once). The user saw it show info.
**Landscape since 2026-12-16** (`afd314f`, `d6ce8f8`): canvas 320x240, `swap_xy`, `FLIP_180 1` is upright in the holder (the user); every screen redone, margins `UI_LEFT` 14. **Holder (2026-12-14, the user):** landscape, on the piano's top centre in the red "chicco" plate's place (the plate is kept): a plain bar on two posts like the red plate's (its curve not copied, the user's call), screwed from below with its two 2.86 x 9.5 screws, and on it a music-stand frame tilted on two pivot screws. The red plate is only held by those screws. **Printed and assembled 2026-12-16** (`enclosure/screen/holder.scad`, steps on `docs/screen-holder.html`); the first frame print buried the 2 lower M2 holes under the knuckles: fixed in the file and the frame reprinted (the user).
**The boom box's own control block (2026-12-16, the user's ask: reuse it):** two slide pots (VOLUME/TONE,
`TOTRV-023 A50KΩ`), the TAPE/RADIO slide switch and, in the old band selector's hole, the KY-040 (the cap pressed
down on the panel and swallowed the click; a folded paper at the bottom of its hole raises it, works). The user names
the sliders **front** (nearer the box's front) and **back**. Lugs mapped with the meter, parts out of the block,
numbers on `docs/teardown/boombox/2026-12-16-slider-lugs.jpg` and `...-tape-radio-switch-lugs.jpg`:
sliders: 1 and 3 track ends (front 45.4k, back 47.4k), 2 and 4 the lever (0 Ohm to each other); log track, lever in
the middle 1-2 38.2k / 2-3 7.8k (front). Switch (12 lugs, 2 positions): 2 is the common, to 1 with the knob toward
the 1/7 end, to 3 toward the 6/12 end (1-2 OL there); the strap joins 4-10. TAPE = lug 2 to 1 (low), RADIO = high. In `docs/wiring.html` (2026-12-16, not wired yet, jobs open: "we will figure it out eventually"): front
slider lever on GPIO 8, back on 9 (ADC1; 1 to GND, 3 to 3V3), switch lug 1 on GPIO 14 (pull-up), lug 2 to GND.
Wired and read on the board 2026-12-16 (`9a33f60`, `main.c` `bbox_read`, only logged: `BBOX  volume|tone N (raw R)`,
`BBOX  switch tape|radio`): both sliders swept 0-4095 both ways with no jumps, the switch flipped low/high each time. **Both sliders are log-taper: straightened in `bbox_straight`** (2026-12-17, the user saw 50 sit far from the middle): lever in the slot's middle read volume 24% (raw 1011 after the flip), tone 76% (3114); each half mapped straight so the middle reads 50. The log's `raw` is the reading before straightening. **TONE is a DJ filter on the PC since 2026-12-17** (my pick of two, the user: "you can choose"; FluidSynth's filter is low-pass only, so not on the toy): the toy sends the slider as CC 117 on channel 16 (`send_tone`, again at link-up), `tools/tone.py` (started by `pc_synth.sh`) reads it off the port with aseqdump and sets `tools/tone.conf`'s filter-chain sink `chicco_tone` (low-pass then high-pass) with `pw-cli s`; middle +-6 flat, bass end low-pass down to 150 Hz, treble end high-pass up to 2.5 kHz. `pw-metadata <id> target.object|target.node` did not move FluidSynth's stream here; `pw-link` / `pw-link -d` did, so tone.py keeps FluidSynth linked into `chicco_tone` each second and, if the filter is gone, to the default sink (a test filter that died left FluidSynth unlinked: silence). Checked by recording the sink: centroid 3.5 kHz flat, 0.4 kHz at 400 Hz low-pass, no bass at 1.5 kHz high-pass. 2026-12-17 tone.py died on a cut-off `pw-dump` JSON mid-slide and the filter stayed muffled: now the node id is cached (pw-dump only when a set fails), errors are caught, and `pc_synth.sh` restarts it if it dies. **VOLUME is the master volume since 2026-12-17** (`keymap_set_volume`, CC7 like VOLUME +/-, slider 0-4095 -> 0-127 linear on a log-taper slider: not judged by ear; RESET and the PC link coming up re-send the slider's level; the buttons still nudge it until the slider moves). Names (the user, one control at a time): **front = VOLUME**, wired backwards (0 V at max), flipped in `bbox_read` since `07ecd84`: reads 100 at max;
**back = TONE**, 100 at bass, 0 at treble; **switch: RADIO = high, TAPE = low**.
**The S3 has two USB ports: the cable goes in `UART` (CH343, `1a86 USB_Single_Serial`).** In the native `USB` port
(`Espressif USB_JTAG_serial_debug_unit`, also `/dev/ttyACM0`) the ROM and bootloader print, then the log stops after
`sleep_gpio` and no MIDI comes over the cable, though the app runs (WiFi up). Check `udevadm info -n /dev/ttyACM0`.

**State 2026-12-06: base and knob plate fastened (inserts + screws, both joints).** Open:
the pots' wiring (ADS1115s on the plate's back?), screen, matrix, LEDs, knob, ESP place, power. **The user's next
step: wire it all temporarily and see** (then decide the layout). Everything is on `docs/boombox-base.html` (tabs: **Main** = current state and next step, **Measurements** =
every number with its drawing, **Archive** = older content, kept at the user's ask; the Main tab stays simple).
- **Main base** (`enclosure/boombox/knob_base.scad`): in the opening, holds (photo `2026-12-04-base-fitted.jpg`; the
  first "doesn't fit" was which side goes where). The user would make its left/bottom tabs a bit longer, "ok for now".
- **Round grille cut out** (the user's call: only the circle, not the whole rectangle): 85 across, 8.5 from the
  opening's left, 15 from its top (C1-C4).
- **Knob plate** (`enclosure/boombox/knob_plate.scad`, every number's source at its top): 10 WH148 pots, rows 3-4-3,
  21 apart, rows 25.25; 3 thick. It sits on the base's front, so each pot's board + pins (3.5 behind the plate: K12,
  the user's estimate, can't be measured) sit in front of the floor and only the round cans go through the circle;
  with the pins counted, only 8 would fit inside the circle itself (my first "10 fit" counted the cans only).
  Printed and fitted, all 10 pots in, "seems fine" (photos `2026-12-04-plate-*.jpg`). That print's tab pockets were
  melted wider; the scad has them moved out to 7.8 from the shaft (K6 said 6.90; the tab sat at the 3.0 pocket's outer
  edge; the user: move it, don't just widen it) and screw holes 4.0. Reprint only when something else changes.
- **Fastening, both joints with brass inserts M3 x 4 x 5 (4.96 wide, 3.96 long)** (the user's call, for both; I first
  applied it to the plate only):
  - main base -> boom box: inserts in the black floor under the base's 3 right holes (floor 4.85 thick there, F1),
    screws **M3 x 8 countersunk machine** (ordered 2026-12-04, Amazon "Jiahezhi" M3 x 4-12 set, arrived 2026-12-06). Head 4.81
    across (S1) in the base's 5.77 countersink (90 degrees assumed): ~0.5 below the surface, no reprint; tip ~3.5 into the
    floor's insert (3.96 long). **Done 2026-12-06** (the user: "seems fine"): marked through the base,
    drilled 4 mm (Bosch HSS metal bit, drill mode, gear 1, slow), inserts heat-set with the iron, narrow (tapered) end
    first, top flush; base screwed down.
  - plate -> main base: inserts in the base's 4 corner holes (now 2.5), drilled to 4.0 (the usual for a ~5 mm
    insert, untried here), top flush or a hair below; screws M3 x 6 socket head from the user's 760-pc M3 kit
    (not in Homebox, offered). **Done 2026-12-06**: drilled from the front, inserts flush, plate on through its printed
    3.4 holes (the scad's 4.0 was for self-tappers, set back to 3.4; the user's "are the holes fine?" caught it: when a
    fastening plan changes, recheck every part file the old plan sized). Both joints done.
- How it holds (2026-12-03): like the removed grille, whose back layer stuck out 2.40 left and 7.58 at the bottom, under
  the aluminium (photo `2026-12-03-grille-back-flanges.jpg`). The base: 2 mm tabs left and bottom, 2.0 thick; the plug
  2.5 mm short on the right and top, so it drops in at the top right and slides down-left; 3 M3 x 10 flat-head screws on
  the right only into the black ledge. Lip past the plug: left 4, top 5.5, right 5.5, bottom 4.
- Measured (the user, ruler/caliper): grille face 108 x 116 = the opening (a paper panel that size fits with a small
  gap); aluminium face to black floor 3; aluminium sheet 0.57; aluminium room around the opening: left 9.54 (to the
  cassette window), top 5.80 (to the dial's chrome frame), right 9 (to the curve; first said 0.9, the photo didn't fit,
  asked), bottom 13.64; M3 flat head 5.37 across. Not measured, on purpose: the floor's thickness (uneven, the user; a
  screw that pokes through only reaches the inside). Only assumption left: the countersink cone's 90 degrees.
- The user's calls: the cassette player stays; the old sliders + buttons section comes out (connected to the dial strip);
  the grey grille is off (glued; aluminium edges bent, fine); the lattice under it gets cut out completely; a base that
  stays plus a swappable plate with the knobs (customizable); easy to insert and holding well matters, looks don't; no
  guesses in a print file (2026-12-03).
- Proposed by me, not built yet: the plate on 4 screws into the base's corners, ADS1115s on its back (3 boards, 10 pots)
  so 4 wires to the ESP; stands out ~5 mm. Back plate for the boards over the mechanism (the green board's old posts).
  Screen, matrix, LED module, knob, ESP place and power: open. The dial's clear half is only its right half, its size
  not measured. Posts read off photos: the two long ones below the lattice match no back-cover screw.
- `enclosure/boombox/knob_base.scad` (STL in `enclosure/stl/boombox/`, gitignored; re-export after any change).
- The cardboard/paper template: `docs/boombox-panel.pdf` is enlarged 1/0.96 for a print with "Shrink to Printable Area".

**2026-11-21, the boom box:** the parts may move into a cassette radio, a "Tokyo Flipper TR-404AL" (the user's;
label: AC 220 V 8 W, BATT 6 V = 4 C cells): it would replace the printed box. Opened (back off, photo in the chat
only): mains transformer top left, radio board (brown) + tuning gang + ferrite antenna on the right half, the cassette
board (green, `TX-N26D`?, photo read) in the middle, the mechanism at the bottom (motor + belt bottom left), the
battery compartment on the left: the only empty space. **The user's call:** the radio parts and the transformer go;
the cassette deck stays as a deck (green board, mechanism, speaker, socket panel) for **lo-fi: the PC's sound recorded
onto tape through its `IN/OUT` DIN socket and played back** (no ESP32 needed for that; later it could switch the
motor through a MOSFET or read the 5 cassette keys). Nothing removed yet; the deck is untested (no tapes, ordered).
**Tested 2026-11-21 on the PeakTech 6080A** (0-15 V 0-3 A), 6.00 V, 0.50 A limit, clipped onto the battery box:
power goes in at the end plate that carries the wires: its centre button (red wire, a cell's tip) is `+`, the plate
and its spring (white wire) `-`, the two don't beep to each other; the two contacts at the other end beep to each
other (the series link). RADIO: a station came in (hard to tune with the back off), 22 mA idle, 24-50 mA playing.
TAPE + PLAY without a cassette: hiss in the speaker, 0.1+ A, the motor's brass pulley spun but **the belt slipped**
(stretched; the flywheel turns freely by hand); with a household rubber band the mechanism and spindles turned, at
6 V and at **5.0 V**. **With tapes (2026-11-26):** PLAY pulled tape out of the cassette (spilled). The cassette sits **upside down** in
this deck (open edge up, head and roller at the top), so in PLAY the tape runs right to left and the **left** spindle
winds. Check the cassette's orientation in a deck before naming spindles (I first gave the open-edge-down rule).
**New belts (2026-11-28):** the main belt (motor -> flywheel and the big beige wheel under it) runs **uncrossed**:
crossed it turned the capstan backwards (a paper strip between capstan and roller went right; it must go left). The
crossed rubber band of 11-26 was right only for its own path. The thin take-up belt (flywheel -> small white wheel with
a red dot) was replaced too; neither fixed the spill. With a cassette, the big beige wheel stopped now and then and
the left spindle with it; **cleaning that wheel's groove, the belt, head, capstan and roller with isopropyl ended the
stalls** (the user). Sound stayed quiet and uneven, the radio no better (not clean; a few stations a bit better), so the
fault is likely in the shared part (volume, amp, speaker; inference). **The user's call: stop repairing the old
electronics; strip them all, keep only the cassette mechanism.** Photos: `docs/teardown/boombox/` (front bay, door,
whole back, mechanism with the rubber band, with the new belt, with the flywheel out).
**Motor cable (2026-11-29):** the boom box's motor has one brown cable (to the green board's corner) with a bare twisted wire and a white
one inside, soldered to the two legs of a 220 uF capacitor. Both wires beep to both battery contacts (likely through the motor's
winding), so the beep doesn't give the polarity. Measured in PLAY with 6.00 V on the battery box: **white `+`, bare `-`, 5.7 V**. Unsoldered and
fed alone (5.70 V, white `+`, no cassette): clockwise seen from the back, as in PLAY, ~0.130 A. So it runs without the boards.
5.0 to 6.0 V: no speed difference by eye, so the speed control is likely inside the motor (a tape's pitch will tell).
**Head cable (2026-11-29):** the big brown cable going under the mechanism holds red, white, black: red-white 309 Ohm, black open (0.L) to
both, black to the mechanism's metal frame 0 Ohm. So likely a mono playback head on red/white, black the ground (head not seen yet).
A thin red + brown pair beside it: 439 Ohm, likely the erase head; unsoldered. The red + white pair on two springy strips by the key bar:
a leaf switch (photo read; likely the motor switch), keep it for the ESP to sense the keys.
The four labelled by the user. **Stripped 2026-11-30, see the State above**: unsolder at the board end, keep wires long, bag the green board. Speaker wires: not traced. TONE and VOLUME are slide pots
(one read off a photo: `A50K`), caps look pushed on, pulling them off not tried yet. Photos: `docs/teardown/boombox/2026-11-29-*`.
After the strip: motor through a MOSFET, head (red/white/black) to the TA7668; what can't be ESP-driven is the keys (mechanical).
**Ordered 2026-11-28 for it:** a TA7668 tape-head preamp board ("Ticha TA7668 Tape Drive Preamp", Amazon.de; listing
photos: TA7668 + KBP206 rectifier + a TO-220 regulator, 2-screw supply terminal, `L GND R IN` / `R GND L OUT` JST
connectors, a 4-pin connector (label unread); listing: "AC 8-16 V or DC 12-22 V") and the MT3608 10-pack (LAOMAO,
"2V-24V to 5V-28V"), to make ~15 V from 5 V for the preamp (the DC goes through the board's rectifier, ~1.4 V lost).
On arrival: Homebox entries (user's OK), a first test, set the boost with the meter before connecting anything; the
15 V shares only GND with the ESP. Chain told the user: head -> preamp -> the Freenove module's PAM8403 -> speaker;
for the ESP to *listen* (follow a beat) a `PCM1808` I2S ADC later. Owned modules can't read the head (PCM5102 and
Freenove are outputs, ADS1115 too slow). **Plan since 2026-12-16 (the user, not started):** no PAM8403 or speaker; the tape's sound goes to the PC the piano's way: head -> TA7668 -> bias (two 10k to 3V3/GND, 1 uF electrolytic, + leg on the ESP side; both from the Homebox assortments) -> the S3's own ADC (12-bit, try before buying a PCM1808) -> streamed over the USB cable next to the MIDI (32 kHz mono ~64 KB/s of ~92 KB/s at 921600) -> the bridge plays it through PipeWire. First: the TA7668 alone (boost at 15 V, head in, headphones on its output); not in Homebox yet (entry offered). Fallback with no code: its output into the PC's line-in. The user dislikes the box's musty smell (told: wash the empty case, bin the
foam, charcoal/baking soda). Tape speed not judged: play a known song at 6 V and at 5 V. Green board read `TX-126D` on a second photo (photo read). Neither the boom box nor the PeakTech is in
Homebox (offer the entries; boom box with the `Salvage` tag). If the speed at 5 V is off, the candidate is an MT3608 boost ("DC-DC Step Up 2V-24V to
5V-28V", LAOMAO, pack of 10, Amazon; check the trimmer and the `MT3608` marking), set to 6.0 V. Before ordering the DIN-to-3.5 mm cable, check which DIN pins
are the input. Ideas from the outside photos: screen behind
the cassette window, the 32x8 matrix behind the dial window, the Volume/Tone sliders as pots, the side knob as the
KY-040. Mains parts out before any 3.3 V part goes in.
**Updated plan (the user, 2026-11-26):** the boom box is only a box for the piano's knobs and parts; **all its old
electronics go** (radio board, green cassette board, transformer), the cassette mechanism stays, run by an ESP: motor
through a MOSFET, the cassette keys read, the sound listened to. Playback only (recording is on the SL 53). An ESP
can't read the head itself (~1 mV, needs a preamp with tape EQ), so modules replace the boards: a head preamp
(LA3161 / TA7668 boards, "Tonkopf Vorverstärker"; check: for a tape head, its supply, often 9-12 V) and a PAM8403
amp for the speaker (or the Freenove I2S module's L/G/R line input, if free). Order told the user: the deck plays a
tape properly with the new belt and the old boards first, then strip; bag the green board as a fallback. Not checked:
which board the speaker wires go to (where the power amp is).
**Belt:** the crossed band's path measured 27.6 cm (thread, the user) -> a belt of ~26 cm around (~13 cm laid flat,
"Faltlänge"; ~83 mm diameter). Flywheel rim flat or grooved: not looked at yet (decides flat vs round/square). Seen
listings: a 180-piece flat set, Faltlänge 4.5-13.5 cm, 1/1.2/2/3 mm wide (borderline: our size at its top end);
a 50-piece 40-135 mm 4 mm set (too wide for the brass pulley, photo read). Bought a set, in use since 2026-11-28.
**Boost:** the MT3608 listing above (LAOMAO, 10 pcs) is the user's candidate "just in case": 6 V for the boom box,
7.5 V for the SL 53, or 9-12 V for a preamp, from 5 V. Set it with the meter before connecting; may whine into the
audio. Ordered 2026-11-28; Homebox entry when it arrives.
**The recorder (2026-11-26, the user's photos, read off them):** an ITT Schaub-Lorenz **SL 53 automatic**, mono
portable cassette recorder with a built-in speaker; label `7,5V === 110-150V/200-240V ~ 5W`, `5331 22 21`; keys
rewind, REC., STOP, START, fast forward, a VOLUME wheel, a green key and a CASS. button (eject?); on the side a mains
inlet and a DIN socket with the tape symbol, 7 pins (the user counted). The user will adapt it to record the songs onto
tape; ordered for that (2026-11-26, in Homebox, arrived 2026-11-26): 3 PCM5102 I2S DAC boards (a tape ESP making line-level audio) and 4 solder DIN 5-pin plugs (a 5-pin 180-degree plug normally fits a 7-pin socket; pins 6/7 of the SL 53 unknown). Ideas: `docs/tape-ideas.html`. "automatic" likely means automatic recording level (not checked).
Idea discussed: an ESP32 can't read a beat off tape (sound only) and tape speed drifts, so to follow a tape it would
listen to the deck's signal electrically (before its volume, not a microphone: the live keys don't get in) and track
the kicks. The user's plan: a second ESP (a spare S3) with a PCM5102 "controls the recording". **Next, once the user
has a tape (the user, 2026-11-26: later):** push a DIN plug into the SL 53's socket unsoldered (does it seat?), then a
sharp straight-on photo of the plug's pin end to map plug pins to socket holes; measure the record input's level
before feeding it (DIN inputs usually want far less than line level: a divider). The PCM5102 is checked (2026-11-29, Homebox); First recording test needs no ESP: idea 1 on the page.

**The Nordmende MC 3060 (2026-11-28, the user's second recorder; next session continues here):** model no.
981.402 H, `6V = 4x1,5V R6` (4 AA); keys CASS. (eject), record, PLAY, REW/REV, F.F./CUE, PAUSE; built-in mic,
BATT/REC lamp, tape counter, AUTO STOP; side panel: `6V` round DC socket, a jack with a symbol (not read), `MIC`, a
smaller unlabelled jack, TONE and VOLUME wheels. Photos: `docs/teardown/recorders/` (both recorders). Battery box: the
two contacts at the left end beep to each other (series link), so the supply goes on the right end: top contact `+`,
bottom spring `-`. On the PeakTech at 6.0 V / 0.5 A: the motor and a cassette turn; a noise from the speaker, the same
at any VOLUME and in PAUSE; no tape sound (the tape played in the boom box); a fingertip on the head in PLAY gives no
hum: **the signal is lost between the head and the power amp** (head wires, preamp, play/record switch or volume
control; not narrowed down). Head cleaning not done yet. Opened from the back: motor, belts, the main board mostly
under a metal shield (`660-500-0`); the head and its wires are on the other side (board out to reach them).
**The SL 53 (2026-11-28):** supply on the battery box from the PeakTech: 5 cells; the top row's `+` and the bottom
cell's `-` beep (the link), so `+` = the bottom cell's `+` contact (left end of the ribbon's slot), `-` = the big spring
at the far right. At 7.5 V / 0.5 A: 0 A with no key down. START wouldn't latch fully; opened from the back (photo
`sl53-inside-back.jpg`; mains transformer `5584-40110`, keep mains unplugged): a bit of belt in black goo (the drive
belt rotted, likely), thrown away. Belt path and the rest of the goo not looked at; no motor or sound test.
**The user's call (2026-11-28):** stop testing; record on the **Nordmende** (the smaller one) the way planned for the
SL 53: a PCM5102 into the recorder's own record input, its own electronics making the bias and erasing. Its playback
signal is lost (above) and cheap recorders often share one amp for record and play (not checked here), so its
electronics likely need fixing first; its inputs are the `MIC` jack and an unread one (no DIN). The SL 53 needs only a
belt for that plan (its record side untested). Our own bias oscillator: only if both fail.
**Nordmende playback fixed (2026-11-28):** the volume control (solder side, the blobs above its window) reads ~8 kΩ to
near 0 middle-to-bottom, jumpy at the `-` end; touching it in PLAY changed nothing. Main board `CS-660` (NEC
`uPC1350C`, no datasheet found), motor board with `uPC1447H` and a 500 Ω trimmer (likely speed). In PLAY the built-in
mic came through the headphones (blowing into it), so the long slide switch on `CS-660` (likely record/play) sat in
its record position; the user moved it by hand and both test tapes play. Not cleaned with contact cleaner yet: may come
back. REC is locked by a cassette's open protection slots (bought tapes; tape over them). Recording through the
built-in mic and playing it back works (the user, 2026-11-28).
Photos in `docs/teardown/recorders/`. The user resoldered some wires to get the board out (which: not noted).
Ruled out on the way: the supply. The BAT/REC lamp flickered with the speaker's noise, but the PeakTech held 6.00 V
and 0.141-0.147 A, and wiggling the clips and the PLAY key changed nothing; the lamp seems to follow the audio
(inference). **The clue that found it: the mic heard in PLAY** (blowing into it, headphones in the earphone jack) =
the record/play switch in its record position. After the fix the same tapes play; ~0.17 A in PLAY.
**Recording from an ESP works (2026-11-29, the user: "seems fine"):** a usual ESP32 DevKit (ELEGOO, MAC
70:4b:ca:25:bc:dc) + a PCM5102 -> a plain 3.5 mm cable from the PCM5102's socket into the Nordmende's `MIC`, no
resistors: the firmware keeps the signal tiny instead. Wiring: `docs/recorder-wiring.html`. A headset cable with one
3-ring plug works (the 3-ring end in the PCM5102, ~1 Ohm through ground and left). Test tones at 8 levels 6 dB apart
(~0.17-21 mV) sounded the same on tape to the user, so likely automatic level (not checked); files play at full scale =
~10 mV. Noise over a faint tone on playback = the cassette sat badly; reinserting it cleared it. Tested at 6.0 V, 0.5 A limit.
- `tape/`: the ESP firmware (ESP-IDF, esp32; plays 32 kHz mono from the USB cable). `tools/tape_play.py x.mp3 y.wav*3
  [--trim s]` (IDF python env) sends files to it; it starts at once, so for hands-on recording play it on repeat in
  the background. A beat alone: `render_riffs.render()` with no layers (rendered TECHNO to `build-host/tape/`).
  The tone test is `../esp32-hw-checks/pcm5102`.
- Not looked at: the PCM5102 wires `L`/`G` the user soldered (not needed now). A cassette's leader (first ~5-10 s)
  takes no recording. The small jack beside `MIC` is likely REMOTE (usual layout, not checked).
- The 30 min beat stopped after 13 min with `the board stopped after ...`: the user had unplugged the board. Up to then
  no fault seen; a whole tape side (30+ min) hasn't been run. The PC names `the board stopped`, not the unplugging.
- Order that worked for a new DAC: a loud tone into headphones (`LOUD_TEST 1` in the tone test, recorder unplugged) before the
  recorder. The first tape pass was made with the PCM5102's GND/VIN not wired (noise only, no error).
- Next (not said by the user): the SL 53 (needs a belt), the boom box strip. Offered: any file the user names.
- `pkill -f tape_play.py` from a command that contains that text kills its own shell: use TaskStop or `pgrep -f 'tape_pla[y]'`.

**State 2026-11-11:** the user's loop saved as riffs #11 Song #5 with the `save-song` skill (first real use; it
worked as written). New: the compact one-screen view on top of a song (the user's ask, now `save_song.py`'s default;
the older songs #1-#10 don't have it, offered, not answered). The user filmed the toy for an Instagram reel (phone audio
~-24 LUFS, boosted to -14 with ffmpeg, video copied).

**State 2026-11-10:** two effect pots changed (the user's picks from a list): Resonance -> **Pluck** (each note starts
at the Filter's cutoff and closes up to 7200 cents in ~200 ms: gen 8 lowered, modEnvToFilterFc opens it back, the
filter envelope's shape on gens 25-29, sent only when the pluck turns on/off; the Filter pot, a layer's recorded filter
moves and Rise/Tape all carry the pluck in gen 8), Detune -> **Glide** (portamento: CC65 on, CC5/CC37 time, 0 off
to 500 ms, kept per layer). Rendered first: on the saw lead the pluck needed the envelope's attack forced to 0 (its
preset has a slow one); the electric piano barely plucks (dark already). **FluidSynth glides only between overlapping
notes by default**: `tools/fluidsynth.cmd` (run by `pc_synth.sh -f`) sets each-note mode on all 16 channels;
rendered, short separate notes glide then. Detune was an Attack (attackVolEnv) for an hour first: the user heard
nothing on the pot's low half and the top silenced short notes (an attack longer than the note never gets loud;
FluidR3's saw lead already swells by itself). The user tried both and made a loop with them, saved as riffs #10 Song #4 (`songs/2026-11-10-song-4.mid`). Then the
`save-song` skill (see Traps: saving a song) and the `LAYER N:` log line, flashed `242fd3c`; not yet used on a new song.

**State 2026-11-09 (late, end of session):** flashed `69913f0`. Fixed: the NRPN cache from `3090806` (filter dead,
reverb's top silent; Traps). The 4th effect pot is a tremolo (was vibrato "wobble", the user disliked it), the 2nd is
Detune (fineTune 0 to -50 cents, kept per layer; was the Echo chick's amount, Echo now fixed at 4 repeats): both the
user's picks from a described list (B attack, C pluck were the others), **not yet heard by the user**, who tests them
next. Cheat sheet: Effects as one row of six (Filter, Reverb, Resonance, Detune, Release, Tremolo). Saved riffs #9
Song #3. The NRPN flood is back (4 messages a channel a step): the load test below matters more now.

**State 2026-11-09 (end of session):** flashed `3090806`: 10 pots (2 ADS1115s, 4 new effects), the 32x8 matrix with
fireworks + bottom-row beat counter on SPI3, NRPN registers not resent on the live channels. Bridge fixed (late WiFi
packets were read as toy restarts and froze the song). Old 8x8 matrix removed. **Open, for next time** (the user: "we
will fix it next time"):
- **No sound at the end**: FluidSynth was routed to the G733 headset, whose sink wasn't running (pw-top rate 0); 161
  notes reached the synth in 20 s. Ask: headset on, or move the stream to the analog speakers (Traps).
- **The toy restarted by itself at 20:17** (~10 min after the flash; bridge: `toy clock went back 610 s`); after it the
  cable was garbled, so the reset reason wasn't read. Restart the service, read `reset reason:` (9 = brownout: the
  matrix on VIN?).
- **Reverb at max buries the keys under a beat** (the user's "sound disappears at max reverb" turned out to be the
  NRPN cache, fixed: re-hear before using this audition; rendered: dry keys 2 dB over their own wash alone, 1.2 dB under the
  rest with the techno beat). Audition waiting: `build-host/audition/reverb/` A +100% (now) / B +60% / C +35% / D +15%
  as the pot's top; the user picks, then cap `MIXER_REVERB_SEND`'s top or the room.
- **Load test after the CPU fixes not done**: before them, core 1 36-49% with the matrix animating (bit-banged), core
  0 up to 91% and ~1300 `SCAN stalled` while an effect pot turned. Beat on, keys, a pot turning 20 s, then compare STATS.
- **Matrix orientation unconfirmed**: do rockets rise? The user thinks module 3 is upside down: maybe seated turned
  in its socket (they're removable), else `dots.c`'s mapping. `DOTS_IN_AT_TOP` / `DOTS_MIRROR`.
- Offered, not answered: the cheat sheet's Buttons section in tiles like Knobs and Chicks.

**2026-11-09:** the 8x8 matrix is off the piano and out of the code (flashed 2026-11-09). ADS1115: one board passed `esp32-hw-checks` check 5 (0x48,
A0-A3 each 0-3242 mV); the other 4 not checked one by one (the user). In `docs/wiring.html` since 2026-11-09: on
D21/D22 beside the MCP23017 (ADDR open = 0x48), VDD 3V3, A0-A3 = 4 effect pots (B10K, the user's pick over layer
faders: "just add what you suggested, we will improve/change afterwards"): pluck (a resonance until 2026-11-10), glide (2026-11-10; a detune, then an attack for a day, before that the Echo chick's amount), release, tremolo (a vibrato "wobble" until 2026-11-09, the user didn't like it)
(`mixer.h`, `fx.h`; `main.c` reads one input per pot read, single-shot). Flashed; the user tried wobble at max (the freeze, Traps). Render-checked first: release 60 ms-1.9 s on the saw lead, Q peaks at the cutoff but drops the level (filter
-2400 cents + Q 480 cB: rms 5183 -> 703), tremolo level swing 17 -> 45 dB, detune -24/-49 cents at 25/50. Their moves during a take aren't recorded.
A second ADS1115 (#2, ADDR on VDD = 0x49, one of the 4 boards not checked one by one) takes beat, keys, filter and
reverb (A0-A3, the user's ask, 2026-11-09); only the metronome's two pots stay on ADC1 (D33, VN); D32, D34, D35, VP
are free. `main.c` steps both boards every 2 ms (`ADS_PERIOD_US`), one input each: a pot every ~8 ms at best, slower
when a scan pass is long. Flashed, both boards answer at boot. If #2 misreads: run `esp32-hw-checks` check 5 on it alone on
the bus (the check reads the first board it finds at 0x48-0x4B).

**State 2026-11-08 (late, end of session):** the user asked what the toy is: a loop-based groovebox; a full song is
performed from one loop by muting and fading layers. Built and flashed: the Layers screen (knob walks the layers, press
mutes at the next bar line; the user used it), BLUE BIRD = undo. Fixed: the bridge said HELLO before FluidSynth was
routed, so the toy's settings were lost at each service start (Traps). Saved the user's loop as riffs #8 Song #2.
Next: the ADS1115 pots as one fader per layer (when they arrive: Homebox entry, `esp32-hw-checks` test first). Later
idea told the user: several loops (scenes, verse/chorus) switched on a bar line. Not done: `loop_check.py` knowing
mutes; the knob's turn direction still unchecked.

**State 2026-11-08 (end of session):** RESET's Hold-off was lost over WiFi (burst trap, fixed). A loop now records
the chicks' notes (Echo, Hold, Octave, Arp, Stutter; `take.c`); the first try cut held notes to 350 ms, fixed and
caught by the new end-to-end test. `tools/loop_check.py` + the toy's channel-16 marks: first run on the toy, a 40-note
take over 38 passes, OK. The user went through chicks 1-3 (Echo, Hold, Octave explained); 4-8 still to go. Hold on
piano works but only lengthens the decay (~0.5 s -> ~2 s, rendered): the user first heard no difference. Ideas
offered: Echo's fade on a pot (ADS1115) or the knob; Wide, Rise, Tape in recordings (they bend or copy the whole
channel, a layer has one).

**State 2026-11-07 (end of session):** the matrix is on the piano and shows "Mix" (falling notes + beat count),
flashed; the user played keys ("seems to work"), the beat rows not confirmed. Looper fixes flashed, not yet judged:
a note pressed just before the loop's start rings on (it was cut at the wrap: a held 2.7 s note played 9 ms,
found by capturing the loop and lining it up with the beat), and a layer records pot 3-5 moves made during its take.
Cheat sheet trimmed to buttons and knobs. Unresolved: the user hears a recorded bass "play 3 times normally and cut
the beginning the 4th time" (Open items); the live page "does not work" for the user (Open items). Offered, not
answered: the "Chicco Piano" menu entry also opening the live page.

**State 2026-11-06 (night, end of session):** flashed, not yet tried by the user: the looper's multiply (a layer
recorded over several passes grows the loop; the user's ask, to have a part and then a pass of silence), a style
button while the beat plays changes only the keys (the user noticed the loop break when DISCO/SLOW ROCK moved the
beat), the Debug screen, the chicks' row on every screen and the chicks numbered the user's way (1-4 top row from the
left; Echo was on chick 8). New: `docs/live.html` (live piano roll, started with the service; not yet seen by the user
in a browser), riffs #7 Song #1 (four layers, read off captures and the log). Ideas offered, not taken up: WiFi off
while the cable works (the chip runs warm, mostly the radio with power save off), SELECT starting the beat on a
playing loop's bar line (Open items), finding the slow key scan (Open items).

**State 2026-11-06 (late, end of session):** new and flashed, not yet tried by the user: the chicks are 8 effects
(`fx.c`; the user checks them next), a loop layer keeps pot 3's fader, a pot left alone needs 2 levels to move (the
tempo flipped 130/131), the header shows the tempo while the metronome is off. Tried and fine: a loop recorded to the
metronome alone stays on it (captured: 3693 ms a pass at 130). The pots are named by the user's sections now (Volume:
beat, keys; Effects: filter, reverb; Metronome: tempo, volume). **Next: the 8x8 LED matrix** (Homebox: single colour,
common anode, Freenove; the kit drives it with 2x 74HC595 + 8x 220R, one column at a time, its tutorial chapter 16).
Plan told the user: the two 74HC595s on D25/D26/D27 (free since the amp went), so it stays off the keys' I2C bus; a
visualizer of what's played (ideas: falling notes by pitch, beat pulse, layers as bars). First an `esp32-hw-checks`
test; the matrix's pinout and where the resistors sit come from the kit's chapter 16, not from a photo. A spare
MCP23017 (I2C, would share the scan's bus) and a MAX7219 (not owned) were the alternatives.

**State 2026-11-06 (end of session):** 6 pots, all flashed and wired: 1 beat, 2 metronome volume, 3 live keys
(CC11, held notes follow), 4 filter, 5 reverb (huge room, the user's pick C), 6 metronome tempo. Filter and reverb
touch only live playing; a loop layer keeps what it was recorded with (the user). FROG = metronome, shown in every
screen's header with a flashing dot (fixed after the user saw it update only on key presses: `same()` in screen.c).
Not yet confirmed by the user: the header dot after that fix. The user
ordered 5 ADS1115 boards (16-bit, 4 channels, I2C; listing photos match the usual breakout, chip marking unread) for
more pots: when they arrive, a Homebox entry (user's OK) and an `esp32-hw-checks` test first, then on the piano's
I2C (D21/D22, beside the MCP23017 at 0x20). VDD on 3V3, not 5 V (its 10k SCL/SDA pull-ups go to VDD). Up to 4
boards by ADDR (0x48-0x4B). #6 Cosmic's rhythm: fixed later that day (the user's own).

**State 2026-11-05 (end of session):** two new EDM buttons: SLOW ROCK = techno (130), ROCK =
dubstep (140 half-time, the growl bass "E" picked by ear from 7 rendered variants). Riffs page:
#3 Warehouse, #4 Bunker (Berlin, aggressive), #5 Riddim Drop; not yet played through by the user.
LEDs turned (beat on strip LEDs 7, 8, 1, 2). Pot bar only for a 3-level turn. The user's taste:
heavy dubstep drops (Skrillex, "heaviest dubstep drops"), drum & bass interesting; a D&B beat
(~174) on another button was offered, not started. The toy's RECORD LED: for later (Future).

**State 2026-11-04 (end of session):** the hiccups are gone (root cause: the bridge's
blocking mDNS lookup, see the MIDI-link notes). New: 3 pots as a mixer and the 8-LED
strip (wired, flashed, every pot reads its full range). Not yet tried by ear: the beat and
keys pots while playing (pot 2's layer job is gone since 2026-11-06). Open: pot 3's
noise (Open items). The amp is off the wiring doc (not used).

**State 2026-11-03 (end of session):** the toy is a small groovebox now: EDM mode on
DISCO (four on the floor) and MARCH (breakbeat), both 124 bpm, keys in A minor, the
synth drum kit; the looper keeps time with the beat and stacks 4 layers (knob press, BLUE BIRD since 2026-11-08, =
undo); a Groove screen shows timing; MIDI goes over the USB cable and WiFi at once.
`docs/riffs.html` lists two songs (#1 on DISCO, #2 on MARCH), the user played #1 through
and found #2's fixed bass fine. The user continues tomorrow: what with, not said (ask).
Ideas offered and not taken up yet: more EDM sounds per layer (bass, pad, lead), a knob
effect (filter sweep) / drop button, 2 more knobs (a second MCP23017 on the same I2C,
the user's later topic), saving a loop on the toy. Not checked by ear yet: the cats and
swapped sounds (2026-10-31). The box plan below still stands.

State on 2026-10-13 (end of session): **MVP done.** Every key and button
reaches FluidSynth over WiFi (the service starts from the app menu, on demand
since 2026-10-24), DEMO plays the Megalovania intro. Latency (estimate from parts, 2026-10-13): ~10-20 ms
key to sound (scan+debounce 4-6, WiFi one way ~3 typ / ~8 worst by ping,
FluidSynth+PipeWire at 64 samples 3-5); the user finds it fine. Since
2026-10-24 the buffer is 256 samples (~5 ms a period, so a few ms more);
not yet judged by ear.
- Done 2026-10-13: the board was reseated and all 32 keys play with a normal
  press (key 20 feels a bit off). Recheck if keys go hard again.
- Looper (RECORD/REPLAY) done 2026-10-13, checked on the toy. In time with the beat and
  with layers (overdub) since 2026-11-03: host-tested and flashed, not yet tried by the user.
- SELECT drum beats done 2026-10-13, checked on the toy (sequence on the PC
  side; the user listened: fine). TEMPO+/- stay octave, each beat has a fixed
  tempo. A loop recorded over a beat isn't lined up with it (could come later).
- Milestone 4 under way (decisions 2026-10-17 above). Four checks: done
  2026-10-13.
- Measured 2026-10-17, all in `enclosure/pages/caliper.html` (same shape as
  mukklet's caliper guide; mark a step `done` with its value as numbers come
  in, part sizes also go to Homebox). The gist: 26 mm between the main board
  and the back shell's floor (12 front + 14 back), 14 mm tall capacitors, so
  12 mm over them. Two flat strips on the back shell floor, between the
  speaker and the round boss and between the boss and the battery box,
  ~36 × 117 each; the 37 mm next to the long rib lands over the key board
  (not measured there), the other 80 mm over the main board. The back shell
  closes as a left-right mirror: measure both shells from the keys-side wall.
- Layout sketch (`enclosure/pages/layout-sketch.jpg`, drawn from those
  numbers): amp under the speaker, ESP32 mini above the battery box, a short
  I2S + power bundle between them. Amp is 11.13 tall with its upright
  headers: solder wires to the pins (a Dupont plug adds ~14), or unsolder the
  headers (the user is fine with that).
- The old chip board's tabs sit in slots, not holes; its pads are 2.52 apart
  (1st to 8th 17.63), so an 8-pin 2.54 header strip soldered onto each slot
  pad group is 0.15 off over 8: fine. Replaces 17 loose wires.
- **Milestone 4 steps: `docs/MILESTONE4.md`**, one at a time, ticked with
  date and result. Step 1 (buck-boost) waits for the user to order one from
  the shortlist there; the user will say when it's in hand.
- **Diode on key 5: done 2026-10-23.** A 1N4148 in key 5's `EF4` line on the
  key board's bottom area (the pad area lies on the rubber strip, no soldering
  there): key 5's own part is pad → black bar → copper box B at the bar's
  lower end → one line left to key 13's box; cut just before key 13's box
  (after: 5–13 OL, 13–21 391 Ω), diode across, stripe on the key 5 side.
  Serial: 5+8+13 pressed 13 times, key 16 never lit; all 32 keys register.
  `matrix.c` knows (`matrix_diodes`): a rectangle corner whose diagonal corner
  has a diode is played, the others held back, so 5+8+13+16 pressed at once
  plays only 16 (the user heard it; by design: 5, 8, 13 could each be a fake).
  Per-key findings: `docs/key-board-map.html` (local page; `KEYS`/`LOG` data at
  the top of its script, each fact tagged measured / seen / photo / open).
  The user is thinking about all 32 diodes (then any chord plays; velocity
  stays impossible: one contact per key).
- **More diodes, 2026-10-25:** only keys whose bottom-comb line runs outside the
  screwed-down part of the key board can get one (2 and 9 can't). Key 1 done
  (cut on the bottom-edge stretch near key 1, 0.761 V from key 9's side in
  diode mode). Key 8 done (its own line, before key 16's box): 7+8+16 clean
  14/14. Rule for every key: diode in the bottom comb's own stretch, before
  another key's line joins it, stripe toward the pad. Keys 6 and 7 done
  2026-10-26 (meter only: 0.6 V across each, ~1.0-1.1 V from key 14 / 15,
  OL swapped). Keys 30, 31, 32 done 2026-10-27 (meter: about 0.6 V across each).
  `matrix_diodes` has 1, 5, 6, 7, 8, 30, 31, 32 (host tests pass; flashed
  2026-10-30; the user played it reassembled: "keys seem to be fine"). Chords
  not confirmed one by one. Still to do, by ear with the back closed: 7+8+15 and 6+8+14 with no fake 16,
  8+15+16 holding notes back instead of a fake 7, and 6+8+30, 7+8+31, 5+8+29
  with no fake 32. In `matrix_diodes` key k is row `(k-1)/8`, bit `(k-1)%8`.
  **Key 16 has no diode** (2026-10-26; the 2026-10-25 notes wrongly said "8 and
  16 soldered", and a plan to "move 16's diode" was built on that; re-measuring
  at the user's suggestion found it). Its bottom comb goes pad → bar → the box
  where key 8's line arrives: no copper carries 16 alone. Possible later: a
  diode on its other contact (a diode works on either contact; there the stripe
  points toward the shared line), or key 8 moved off the box. The user: skip
  such keys, do the easy ones.
  Next keys: any the user can reach (the user found 26–32 easy, 2026-10-27). Key k's diode makes
  k + any key in k's row + any key in k's column play clean (21 three-key
  chords per key).
  What the 8 diodes change (calculated 2026-10-30 from the grid and
  `matrix_ambiguous`, not played one by one): 4462 of 4960 three-key sets clean,
  4288 without diodes. Blocked shapes are those with two keys 8 apart plus one in
  a same row: major 1st inversion `k k+3 k+8`, minor 2nd inversion `k k+5 k+8`,
  augmented, and 7ths built on them. Those now work only at: `1 4 9`, `5 8 13`,
  `22 25 30`, `23 26 31`, `24 27 32` (major); `1 6 9`, `22 27 30`, `23 28 31`,
  `24 29 32` (minor). Every other close major or minor voicing plays anywhere.
- **State 2026-10-30 (end of session):** the toy is reassembled and played fine with
  all 8 diodes flashed; the knob and Play screen work (the user saw them). Next: the
  box. The draft is in `enclosure/README.md`; the user builds the cardboard mock-up
  (`enclosure/cardboard.py`, the notch is cut by hand) and tries it behind the toy.
  Soldering the 16 lines to the MCP23017, the 4-wire cable and the move to the mini
  come after. The amp is set aside (the user: "forget about the amp for now").
- **State 2026-10-22 (end of session):** the 16 toy lines run through the
  MCP23017, every key checked by the user; the amp passed its check on the
  WROVER. Next: the amp on the piano (wire it per `docs/wiring.html`, then
  milestone 4 step 4: I2S + a synth voice), then the NiMH batteries (step 1,
  the buck-boost, still to be bought).
- **The amp:** tested 2026-10-22 in `esp32-hw-checks` (tone plays, see
  `docs/MILESTONE4.md` step 2); on the piano: next (pins free since 2026-10-22). Chips printed on the board: ES7148 (DAC) + PAM8403 (amp);
  speaker outputs are headers `L+ L- R+ R-` (read off a sharp photo; the
  Homebox `Pins` field lists only the I2S/line pins). PAM8403 outputs are
  bridged: the speaker goes on `L+`/`L-`, neither to GND. VCC 3.3-5 V per the
  board, so feed it from a regulated rail, not straight from the batteries.
- Deferred: where the chip slot lands under the back shell (decides wire
  length; check by holding the back shell over the front one). Firmware
  updates with the case closed (OTA vs a USB hole), mounting.

Future improvements:
- The toy's own LED next to RECORD as a recording light (the user, 2026-11-05, for later). Its
  path from the old chip was never measured; the toy has 2 LEDs, the other lights straight from
  the batteries. Guess, not measured: the slot's `CD0` (the one non-key pin besides power/audio).
  When the toy is open: batteries out, a sharp photo of the main board at the LED's legs, then
  beep each leg to the slot pads (`CD0` first). If it reaches a pad, drive it from D25 through
  the slot (check for a series resistor first). Instead of a separate plain LED (not needed:
  the strip shows everything).
- A custom key board with a diode on all 32 keys (the user's idea, 2026-10-30,
  parked): the current board can't take them all. Same grid, the old board stays
  as a fallback. The hard part is the fit (pads under the domes, screw holes,
  outline), not the circuit. First: a 1:1 flatbed scan, the clearance behind the
  key board, what's on the domes' underside.

Open items:
- `docs/live.html` doesn't know the layers' echo channels (MIDI 7, 8, 14, 15 since 2026-12-16): a loop's echoes show
  as unknown sounds. `tools/save_song.py` reads layers from channels 3-6 only (echoes come from the chicks there, fine).
- **The key scan runs every ~7 ms, not 2** (Debug screen / `STATS`, 2026-11-06, the toy idle): a pass's work is
  ~5.3 ms (worst 7.7) and core 0 ~60% busy, so debounce is ~21 ms, not ~6. Not the I2C clock (already 400 kHz).
  Not looked into: time each part of the pass (the 8 MCP23017 row writes + reads, the pots' 8-sample ADC reads,
  `show()`, the sequencers) with `esp_timer_get_time()` around each, printed in the STATS line. The user hasn't
  noticed lag.
  Worse since the beat or metronome runs (2026-11-07, matrix on): idle core 0 66-67%, pass ~6.4 ms (worst ~11),
  scan gap ~12 ms; once FROG/SELECT start, core 1 (the screen) jumps 2% -> ~25%, the pass to ~7.8 ms (worst ~20-27)
  and the longest gap to ~22 ms; `SCAN stalled` >20 ms was logged ~1600 times in one session. Whether the matrix
  (1 kHz timer, `gpio_set_level` x50 a column) or the screen redrawing on every click/step causes it: not measured.
  A key needs 3 equal scans, so ~60 ms with 20 ms gaps: a very short tap could be lost.
- The knob's direction: checked 2026-12-16 (in the boom box block): turned right = `KNOB CW`, left = `CCW`, the
  press registers with the cap (paper spacer). Pressing it mutes a layer on the Layers screen (2026-11-08; it was undo, now BLUE BIRD).
- SELECT starts the beat at the press, not on a playing loop's bar line: stop the beat
  under a loop recorded with it and start it again, and they drift apart (seen in the
  code, 2026-11-03, not reported by the user). The song plans use REPLAY for the
  breakdown so the beat never stops. A fix: start the beat at the loop's next bar line
  (the looper would keep its bar length).
- **Pots jitter at rest, then stopped** (2026-11-04): not one bad pot. Pots 1 and 2 left
  mid-travel both jumped ~7 levels (pot 2 ~18 changes a second, 86-95); a pot turned to an
  end reads steady (clamped), which is why only pot 3 looked noisy at first. The jitter kept
  the LED bar up for good (no beat count). Not the LED strip (V unplugged: same jitter).
  Then the bridge lost the cable for ~3 min (20:57, `cable: gone`), the board restarted and
  came back garbled (service restart fixed it); since then every pot is still, with or
  without the beat and a loop playing (not WiFi load either). Guess, not proven: a bad USB
  contact making 3V3 noisy. If the bar sticks again: count `POT` lines over 10 s, hands
  off, then wiggle the USB plug. No cap on pot 2 since 2026-11-09: without its 1 uF cap it flipped 13<->14 ~23 times a second at rest; the user
  swapped the pot instead and the new one read still (12 s, no POT line from any pot). So that pot was bad, at least then.
  2026-11-05, again (board flashed ~1 h before, the user had turned pot 2): hands off, pot 2
  at ~92 hopped 89-95 (~90 changes / 10 s), at ~64 hopped 61-66 (68); pot 1 at ~58 at the same
  time only 55-59 (~15), its hops not at the same moments as pot 2's. A board restart (the user)
  cleared it: pot 2 at 70, 0 changes in 10 s. Twice now a restart ends it; what starts it isn't known.
  The cable came up garbled after that restart (service restart fixed it, see Traps).
  Later 2026-11-05: back with a loop + beat after turning pots; a reset from the PC (serial_log.py,
  nobody touching) cleared it too, so not only handling. Beat alone (no loop): no jitter.
  `tools/pot_watch.py` (background) stamps the log into `build-host/pot-watch.log` and flags
  `JITTER START/END` (>=6 reversals within 6 levels in 3 s). Caught: 20:19 pot 2 at ~27, ~11 s
  after a turn, loop + beat on; 20:26 pot 2 87-93 for ~4 s and the other two +-1 at the same
  moments while the user moved the modules and all wires (then settled). Suspect, not proven:
  the LED strip's current spikes on the shared 3V3/GND (a WS2812 runs on its data line with V
  unplugged, so the 2026-11-04 V-only test didn't rule it out). Test when the bar is stuck: pull
  the strip's V and data both.
  The log has no timestamps: take a window by byte offset (`stat -c %s`, `timeout 10 tail -f`,
  then `tail -c +offset | grep -a POT`), or read `build-host/pot-watch.log` (pot_watch.py).
  Symptom handled 2026-11-05 (flashed, not yet judged by the user over a session): a key press
  tipped resting pot 3 a level (118<->119 in step with DOWN/UP lines) and lit its white bar; now
  each read is the mean of 8 and the bar needs a 3-level move (`MIXER_TURN`), so 1-2 level hops
  no longer hold the bar up. The noise itself (key press / WiFi / screen load on 3V3?) is not
  found; if the bar sticks again, the hops are bigger than 2 levels: check pot-watch.log.
- The 2026-11-03 cable/WiFi winner flips and the 94 ms slow key: not seen again with the
  cable clean (2026-11-04, only `the cable` won); the 2-minute lookup stall
  explains slow keys like it. Closed unless they come back. **Back 2026-11-07:** the bridge flipped to `WiFi` and back
  every ~5-30 s for minutes (cable output still readable); not looked into. Again 2026-11-08 (20:55, every ~10 s).
- **"Plays 3 times normally, the 4th time cuts the beginning"** (the user, 2026-11-07, a 2-bar bass = #6 Cosmic's,
  on SLOW ROCK with the metronome): `arecordmidi` of the bridge's output showed 16 identical passes, each first note
  on the metronome's beat 1, nothing late in the bridge log. The user is sure something is wrong ("you see nothing,
  but there is an error somewhere"). Not checked: what comes out of the speakers. Next time: `pw-record` the sink for
  a minute while it happens and compare the start of every pass in the audio (FluidSynth voices, xruns).
  2026-11-08 a similar report ("it should have played without interruptions") was a 4-bar loop whose bar 4 held
  one note (MIDI and the headset's audio both regular); the next one ("the end notes get cut") was real, the 350 ms
  echo bug, found only by comparing the take with its playback. Next time: `tools/loop_check.py record` first.
- The live page works for the user (2026-11-08, opened at http://127.0.0.1:21929/; the 2026-11-07 "does not work"
  was never explained). Its trembling is fixed: the "now" line under the roll wrapped with many notes and resized
  the canvas several times a second (a pitch-range fix alone didn't change it). Still offered, not answered: the
  "Chicco Piano" menu entry also opening the page.
- FluidSynth renders #1 at `pc_synth.sh`'s gain 1.0 ~9 dB over full scale; whether the
  live output clips: 0.01-0.04% of samples with keys + beat (2026-11-09 render), negligible.
- **Fixed 2026-11-06 (a style button no longer touches a playing beat): a style switch while a loop plays moved the
  beat off the loop** (seen in a capture, the user noticed it too): DISCO (124) then SLOW ROCK (130) during Song #1, each switching at the beat's own bar line, left the beat and
  the metronome 86 ms (3/4 of a 16th) after the loop's start; a layer recorded then (layer 4) is on the beat, the older
  three are early. Fix idea: while a loop plays, a new beat starts on the loop's bar lines.
- No way to save a loop on the toy: a song is captured on the PC (`songs/README.md`)
  and the capture holds no program changes, so its sounds are assumed.
- The 1N4148 from the 2026-10-22 test in the `AB0` wire (`docs/wiring.html`,
  "Diode test"): out or still in? Not confirmed. Two diodes in series on key 5
  (~0.9 V) may exceed the MCP23017's input-low limit; key 5 played on
  2026-10-23, so either it's out or it's fine. Update the wiring doc either way.
- Homebox toy entry (needs the user's OK): the key board is modified, one trace
  cut and 1N4148s on keys 1, 5, 6, 7, 8, 30, 31, 32 (2026-10-23 to 27).
- Homebox, needs the user's OK: the WROVER's port is `/dev/ttyUSB0`, CH340
  (`udevadm` ID_MODEL `USB_Serial`; the DevKit's is `CP2102_USB_to_UART...`),
  the entry still says "port not checked".
- Homebox, TFT 1.69" (needs the user's OK): the CS-on-GND result (blank with SPI mode 0).
- Homebox, toy entry (needs the user's OK, not asked yet): key board
  314 × 29 (25 wide from 191 on); removed chip board 75.75 × 15, 11.47 tall,
  three 8-pad tabs, pads 2.52 apart.
- Main board marking `9105C` is read off a photo only; read it on the board
  next time the main board is unscrewed (not worth opening it just for this).
- Button domes: white rubber with a black carbon pill (user's photos
  2026-10-13, not measured); not in Homebox yet. Low value (every button
  already works); seeing a dome needs the toy open. Pressed resistance can be
  read from the breadboard without opening: DevKit USB unplugged, DEMO =
  GPIO17 + GPIO33, Ω mode.
