# Firmware modules: full notes

Moved out of CLAUDE.md on 2026-12-17: the full history of each module (some of it out of date: the chicks were
replaced 2026-12-17, the knobs moved to the plate and the ADS1115s; CLAUDE.md has the current state).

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
  7 Stutter (held: retrigger on 16ths), 8 Wide (two copies +-12 cents, in the synth since 2026-12-22). Grid: the beat's, else the
  metronome's tempo. Bend range 12 (RPN, `fx_setup`, at boot and link-up). `send_midi` copies every CC and program on
  channel 1 to channels 11-13. Rendered first: bend RPN and CC64 work; CC93 chorus and CC10 pan did nothing on the saw
  lead. The looper records the notes the chicks make (`take.c`, pure, 2026-11-08, the user's ask: a take with Echo
  and Octave played back plain): Echo's repeats, Octave, Arp, Stutter, Hold as late note offs, the keys' notes on the layer's
  channel, Echo's repeats on the layer's own echo channel since 2026-12-16 (`LOOP_ECHO_CH`: MIDI 7, 8, 14, 15 for layers
  1-4, the last free channels; same program and frozen pots as the layer). Before, echoes shared the layer's channel and
  an echo over its still-held key was left out (it cut held notes to 350 ms, 2026-11-08), so held notes recorded without
  their echoes (the user noticed; a capture showed 1.9 s notes, 0.35 s repeats). Not Rise, Tape (channel-wide bends); Wide since 2026-12-22 (last section).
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
  busy, a scan pass ~5.3 ms of work (worst 7.7), so the scan ran every ~7 ms (measured and
  shortened 2026-12-22: "The key scan, measured", below); core 1 (screen) 2-5%, heap 160 KB.
  `chord.c` (pure) names the held keys for `ui.c`'s Play screen; `FONT_BIG`
  (`tools/gen_font.py`, ASCII only) is its big chord name.

## The MIDI link, EDM mode, the cat SoundFont (full notes, moved 2026-12-17)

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
- `tools/gen_cat_sf2.py` + `tools/sounds/` (free recordings, see its README; the
  table `CATS` lists them): ROCK's program 19 was a cat (off the button since 2026-11-05, ROCK is dubstep; the file and entry stay), NEW AGE's 88 a deeper
  Siamese (2026-10-31; ~0.9 s at F3, a ~0.15 s blip at C6). `pc_synth.sh` builds `build-host/cat.sf2` and
  loads it after FluidR3; the last SoundFont loaded with a program wins, so only 19
  changes. Tuning: rendered through FluidSynth, within 1 cent at F3 to C6 of the
  meow's centre pitch (it glides, as a meow does). A low note plays slower and longer
  (F3 ~3 s, C6 ~0.5 s). The beat on SELECT is unchanged. FluidSynth refuses an SF2
  whose INFO strings have an odd length.

## The S3 move, the wiring doc's old pin list, the matrices (full notes, moved 2026-12-17)

- **32x8 matrix, a random visualizer** (2026-11-09, the user's idea, "like the old Windows Player"): the MAX7219
  board on D25/D26/D27 (VCC on VIN), mounted standing up: 8 across, 32 tall (the user; which end is up and where
  the IN header sits: not told yet). `archive/docs/matrix-random.html` previews, upright, 8 music-reacting scenes (A Spectrum, B Ripples,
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
  git at `007f8a5`; D25/D26/D27 are free again. `archive/docs/matrix-ideas.html` (9 picture ideas) stays. Likely successor:
  the 32x8 MAX7219 board (Homebox, both passed `esp32-hw-checks` check 4 on 25/26/27, 2026-11-09), not decided.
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

## The Build section of CLAUDE.md as of 2026-12-20 (moved 2026-12-22)

Word for word, the most recent of the notes in this file.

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
  one and the passes it added (`length_before`, 2026-12-19: the loop stayed doubled, so the user's retaken 4-bar layer
  played only every other 4 bars) (the knob's press until 2026-11-08; BLUE BIRD was an open hi-hat); `looper_mute` silences a layer and brings it
  back, on the next bar line with a beat/metronome, else at once (2026-11-08, the Layers screen, below); RESET erases it), `rhythm.c` (SELECT: a drum
  beat per style button, one bar of `x`/`X`/`.` steps per drum; while it plays a style button changes only the
  keys' sound, not the beat or its kit (the user, 2026-11-06: it used to switch at the beat's bar line and moved the
  beat off a playing loop); velocity 70, not recorded by the looper). They send through
  `midi_out.h`'s callback. The line-pair finder that mapped the grid is in git (`233c8c3`).
- Other firmware modules (pure = host-tested, no ESP-IDF includes). Their full history (why each choice, what was
  tried and rejected): `docs/firmware-notes.md`.
  - `encoder.c` + `encoder_decode.c`: KY-040; `main.c` turns knob events into the screen shown, logs `KNOB ...`.
    Knob screens: Status, Play, Layers, Beat, Debug, Spectrum (enum `UI_SCREEN_SCOPE`), Check.
  - `groove.c`: the beat's step grid (strip's and matrix's beat count); its press-timing functions are unused.
  - `mixer.c`: the 10 plate knobs (2 on ADC1, 8 on the two ADS1115s), smoothed, mean of 8, `MIXER_WAKE` (a knob left
    alone 0.5 s needs 2 levels to move), `MIXER_TURN` (LED bar only for a 3-level move). Beat scales the drums'
    velocity; Keys is CC11 on channel 1 (held notes follow). A loop layer keeps the knob levels it was recorded with
    (`mixer_freeze_layer`, the user: "we shouldn't touch the recordings") and records Drive/Keys/Filter/Reverb/Phaser moves during
    its take (`looper_pot`, CC 102+knob). Sent at most every 30 ms and at link-up. **FluidSynth 2.3.4 ignores CC74 and
    CC91 is inaudible**: Filter is the SF2 NRPN (99=120, 98=8 initialFilterFc, LSB 38 before MSB 6), 0 to -4800 cents;
    Reverb the same NRPN on gen 16 (reverbEffectsSend), -100%..+100%. `chicco_synth.c` sets the room (size 1.0, damp 0,
    level 1, width 1, the user's pick). Pluck/Glide/Release/Tremolo: see the 2026-11-10 notes in `docs/HISTORY.md`.
    LED bar colours per knob: `leds.c`. An unwired ADC pin floats: wire before flashing.
  - `metronome.c`: a woodblock click (program 115, notes 84/77) on its own channel 9 (`METRO_CH` 8), 150 ms ahead,
    dry, never recorded; its tempo is the beat's, playing or not (`metro_follow`; a loop without a beat keeps its own), Metro volume = VOLUME +/-. Follows the beat's grid while it plays; on
    during a playing loop it starts on the loop's bar line (`metro_align`). Header: `Click N bpm`, a dot flashing per
    click, red on beat 1 (`metro_flash`).
  - `fx.c`: the chicks (current list in Next step). Grid: the beat's, else the metronome's. Bend range 12 (RPN,
    `fx_setup`). `send_midi` copies every CC and program on channel 1 to channel 11 (Echo; Wide had 12-13 until 2026-12-22, last section).
    **Chick numbers are the user's**: 1-4 the top row from the left, 5-8 the bottom row; chick 8 is at the BLUES end.
    Bottom row of every screen shows their initials, cyan while on.
  - `take.c`: the looper records the chicks' notes (Echo's repeats on the layer's own echo channel `LOOP_ECHO_CH`:
    MIDI 7, 8, 14, 15 for layers 1-4). Wide: last section.
  - `leds.c` + `strip.c` (RMT, WS2812, channels capped at 24/255 on 3V3): LEDs 1-4 the layers (cyan/magenta/yellow/
    orange, recording blinks red, muted dim), 5-8 the beat's count (`LEDS_TURN` 2: the strip lies in a circle); a knob
    turned shows a bar for 1.5 s.
  - Layers screen: one row per layer; the knob walks the rows, its press mutes at the next bar line.
    `tools/loop_check.py` doesn't know mutes (a muted pass reads as missing notes).
  - Spectrum screen: `tools/scope.py` (started by `pc_synth.sh` with a Python that has numpy; the service's
    `/usr/bin/python3` has none) records the `chicco_tone` sink and sends 32 band levels as `SCOPE` lines to the bridge
    on 127.0.0.1:21930, which writes them down the cable (`midi_link_scope`). UART RX buffer 2048 for the long lines.
  - `stats.c`: the Debug screen (core loads, RAM, scan gap and pass time, uptime) and a `STATS ...` line every 10 s.
  - `chord.c` names held keys for the Play screen (`FONT_BIG`, ASCII only).
- `main/midi_link.c` (+ `main/wifi.c`, off since 2026-12-14): protocol in `main/midi_link.h`. The PC says `HELLO`
  once a second; the toy sends each MIDI message twice with a sequence number. Packets carry the toy's send time: the
  beat, DEMO and loop run `MIDI_LINK_LEAD_US` (150 ms) ahead and the bridge plays them at their time; live keys play at
  once. **Over the USB cable**: console UART at 921600, frames `0xF5 len packet sum` between the log lines; the toy's
  log goes to `build-host/toy-serial.log` (truncated at each service start). With WiFi on, the bridge plays whichever
  copy comes first and logs `playing what comes over the cable|WiFi`. Stall logs: toy `SCAN  stalled X ms`, bridge
  `bridge busy`, `late: X ms ...`, `slow key: X ms ...`. **Never block in the bridge's main loop** (2026-11-04: a
  once-a-second mDNS lookup there blocked ~250 ms every ~2 min: the hiccups). History: `docs/firmware-notes.md`.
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
- EDM mode (the user makes simple electronic music, doesn't learn piano): every style button (current list in Next
  step); RESET gives the chromatic piano. Keys play only A natural minor (`keymap_key_note`: key 1 = A1, 7 keys an
  octave), velocity 55. Drums: kit 30 (`EDM_KIT`, `tools/gen_edm_kit_sf2.py`, tanh drive 2.5, loaded after FluidR3 by
  `pc_synth.sh`). ROCK's growl bass is program 38 from `tools/gen_growl_sf2.py` (voice `reese_square`, the user's
  pick "E" of 7; disliked: filter-sweep and vowel wobbles). `tools/gen_cat_sf2.py` (cat meows, off the buttons, kept at
  the user's ask). FluidSynth refuses an SF2 whose INFO strings have an odd length. History: `docs/firmware-notes.md`.
- `docs/riffs.html`: the songs page. Each piece is `PIECES` data at the top of its script (layers of keys as `notes`,
  `octave: -1`, a layer's `program`, `octave`, `chicks`, `fx` knob levels and the song's `drive`, `beat_level`
  from `tools/save_song.py`); `compact: true` opens on a one-screen summary; each song is its own view
  (`#<slug>`) and names its `button` and `beat`. Listen plays "as the toy plays it" (clips from `tools/render_riffs.py`:
  FluidSynth + FluidR3, beat and velocities read from the firmware sources, into gitignored `docs/riffs-audio/`; rerun
  after changing a piece, `render_riffs.py "#20"` for one song) or "page synth" (WebAudio). The page synth's `BEATS` copies `main/rhythm.c` (change both).
  After changing a chord or `matrix_diodes`: `tools/check_riff_chords.py`. Songs #1-#20 and what each is (layers, keys,
  capture file): `docs/riffs-notes.md`.
- `docs/live.html` + `tools/live_server.py` (2026-11-06, the user's ask): what the PC plays, live, at
  http://127.0.0.1:21929/ (started by `pc_synth.sh`, so it's up while the service runs). The server runs `aseqdump`
  on the "Chicco Piano" port and streams each message to the page (Server-Sent Events); the page draws a scrolling
  piano roll: keys white, loop layers in the LED strip's colours, chick copies faint, drum lanes, the metronome's bar
  lines, tempo and bar:beat from its clicks (else from the kicks). Sounds sent before the server started are unknown
  (no name on the chip). Tested from a recorded stream in headless Firefox (call `resize()` and `draw()` before the
  screenshot, or it catches an empty frame); not yet seen by the user.
- `docs/boombox-base.html`: the boom box knob base (2026-11-30), see `docs/boombox-and-tape.md`.
- **Beat maker** (2026-12-19, the user's ask; picked layout B on the try-out page `archive/docs/beat-maker.html`): switch on
  RADIO = the keys make **the draft** (`RHYTHM_DRAFT`, a ninth beat on no button, since 2026-12-20: the user, "saved beats better
  not to be assigned to any beat button"; a button changes only from the page) (1-16 steps, 17-26 the drum (26 = Rumble), 27 nothing (a gap, the user's ask), 28 the other bar of a two-bar beat, 29 save to the PC's list, 30 undo, 31 copies the
  style button's beat, 32 empty), TAPE = notes. `beat_edit.c` (pure), `beat_store.c` (NVS, saved 2 s after the last change,
  a flash write stops both cores for ms), `ui.c` `beat_screen` (comes up by itself on RADIO). Each style button has its
  own beat: `rhythm_t.own`, else `STYLES`; both play as bits per drum through `rhythm_beat`, hits sent in the toy's lane
  order. Logged as `BEAT  NAME own` + a line per drum on SELECT and on saving; `save_song.py` keeps it as `own_beat`, the
  riffs page and `render_riffs.py` play it. A style's `STYLES` entry changed later doesn't touch a saved own beat.
  On RADIO the Phaser knob (Beat tempo there) sets the beat's tempo (`beat_tempo`, 2026-12-20; a real turn only, not under a playing
  loop); on TAPE it's the phaser. An own beat keeps its own tempo, length and loudness (`rhythm_beat_t` bpm, steps, `from`): **read a beat that plays
  through `rhythm_now()`, not `rhythm_style()`**.
- **My beats** (2026-12-20, the user's ask): `docs/beats.html` at http://127.0.0.1:21929/beats (while the service runs;
  right-click Chicco Piano in the app menu): what each style button has, the draft, and the saved beats: listen, put on a button,
  edit, duplicate, delete. The list is `docs/beats.json` (commit it when it changed), `tools/beats.py` behind
  `live_server.py`. PC -> toy: `BEAT <line>` / `BEAT ?` / `KEPT <text>` datagrams to the bridge's port 21930, down the
  cable (`main/beat_line.h`, with a checksum); toy -> PC: `OWN   y|n <line>` and `KEEP  <line>` in its log. The bridge passes
  nothing down in its first 3.5 s. `test/test_beats.py` runs it against a fake toy (in `tools/test.sh`). Listen plays the
  kit's sounds in the browser, rendered once into `build-host/beat_kit.wav`.
  `test/beats_page/run.sh` clicks through the page in headless Firefox against a fake toy (run it after changing the page).
  **A new drum changes `rhythm_beat_t`, so the beats in flash**: read the old layout too (`beat_store.c` `nine_t`).
- `docs/how-scan-works.html`: animated explainer of the row-by-row scan and the ghost (local page).
- **Board: ESP32-S3 DevKitC-1** since 2026-11-21 (Homebox unit `cc:68:c7:97:ee:4c`; its XMC flash 20 70 18 needs the
  bootloader fix from `../esp32-hw-checks` s3-selftest; port `/dev/ttyACM0`, CH343, the bridge's open doesn't reset
  it). **The matrix's 5 V needs the board's `IN-OUT` solder bridge closed** (closed 2026-11-21; open, 5Vin read 0.6 V
  and the matrix stayed dark with no error). Open it again before any battery or supply feeds 5Vin. Spare S3s ship
  with it open. Old notes naming D-pins, `/dev/ttyUSB0` or CP2102 are the earlier DevKit's.
- `docs/wiring.html`: **the wiring doc**, every ESP32-S3 pin and what goes on it (local page). The only source for
  pins: read it, don't trust pin names in notes. Update it with every wiring change, in the same step as the wiring
  (2026-11-07 the matrix went on without it until the user asked).
- The BLE-MIDI version (NimBLE, `ble_midi.c`) is in git at `923500c`; the 8x8 LED matrix (`ledmx.c`, `viz.c`) at
  `007f8a5`.
- **32x8 MAX7219 matrix, fireworks** (2026-11-09, the user's pick D of 8 scenes in `archive/docs/matrix-random.html`),
  mounted standing up (8 across, 32 tall): `fireworks.c` (pure: a note on channels 1-6 launches a rocket in its
  pitch's column, the next beat bursts it; the bottom row counts the beat; dark 2 s after the beat stops) shown by
  `dots.c` (core 1, SPI3, a frame only when it changed). `DOTS_IN_AT_TOP` / `DOTS_MIRROR` are guesses: the user hasn't
  said which end is up.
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

## The two decks (2026-12-22)

The user's idea: "creating song A and putting it on the DJ control, and while it plays song A, I am preparing song B".
Song B is heard by everyone for now ("make it simple for now, to test the MVP").

- **Why the PC plays them, not the toy:** core 0 was ~50-65% busy with scan gaps to ~22 ms with a beat on, and all 16
  MIDI channels are taken. The bridge already gets every message with its time, so a deck replays what was *heard*
  in the loop's last pass (`tools/deck_player.c`): layers, echoes, beat, Pump, knob moves and mutes need no code of
  their own there.
- **Load:** the toy picks a bar line at least a whole pass after the last change (layer, mute, beat), plays up to it,
  clears the looper, stops the beat, prints `DECK  L`. The bridge cuts the pass at that time, not when the order comes
  (150 ms before): the last notes are still on their way then. An odd number of bars with a two-bar beat is taken twice.
- **Times come up to 100 us early** (the packet's delay is in 100 us steps, rounded down): the pass is cut 300 us
  early on both ends, or the first downbeat would be missing, and per channel the order of arrival is kept.
- **Clock:** decks run on the toy's clock (`clk.offset`). A quiet toy empties the 5 s window, so the last offset is kept and
  the toy sends CC 114 on channel 16 once a second while a deck has a song. The toy's clock going back empties the decks.
- **Tempo:** a deck started while something plays is stretched to its bar (`scale`); alone it plays at its own.
- **Synth:** 48 channels, each with its own reverb: ~6% of a core against ~2% in an offline render, 13% live. Channels
  26 and 42 have to be made drum channels (`fluid_synth_set_channel_type`). Offline renders stay at 16 channels, bit
  for bit as before. The EQ is Linkwitz-Riley at 250 and 2500 Hz, measured: flat 0.0 dB; Bass at 0 = -56 dB at 50 Hz,
  -32 at 100. The master volume is on the deck's strip (CC7 of the keys' channel).
- **Checked:** `test_deck_player.c` runs the real looper and beat into it and compares five rounds; `test/bridge_deck.py`
  runs the real bridge against a fake toy on a pty: 0.07-0.31 ms off, the toy silent for 4 s.
- **Known limits:** a drum pad hit live during the taken pass is in the song; a pad held over the hand-over is struck
  again on the bar line; the desk's positions are unknown until each control moves; songs on decks are lost when the
  service or the toy restarts; RESET leaves the decks playing.
- The desk's ▶‖ was RECORD and its faders, Bass knobs and crossfader the layers' levels until then
  (`keymap_set_layer_levels` is still there, called by nothing).

## Wide in the synth, shared notes, the sliders (2026-12-22)

- **Wide is recorded now** (the user: "strange not to record all effects"). It was two copies of each note on MIDI 12
  and 13, and a layer had no channels left for its own. Now the toy sends CC 113 (`MIXER_WIDE_CC`) on the keys' channel
  or a layer's, and `tools/chicco_synth.c` plays every note of that part on two more FluidSynth channels past the 48 that
  MIDI reaches, +-12 cents (`GEN_FINE_TUNE`), with all the part's settings. A layer keeps the switch as it is when it
  closes, like Pump; a deck replays it like any setting. MIDI 12 and 13 are free.
- Measured on renders: with the detune made by pitch bend as before, new against old is -119 dB, so the only change is a
  hundredth of a cent. Without Wide, songs differ by less than a 16-bit step (-136 dB).
- Load, 80 channels, offline: 10% of a core with five parts of chords, 11% with all five wide, 19% with a long Release
  too. That took 346 voices, over FluidSynth's default 256 (it would have dropped notes): `synth.polyphony` is 512.
- **Chord lost notes when two chords overlapped** (15 -> 13 share A and C): letting go of the first sent the off of the
  shared notes, and FluidSynth ends every voice of a note at one off. `fx.c` `note()` counts them, as `take.c` did for the
  loop. The same for Echo.
- **VOLUME and TONE hopped at rest** (tone 52, 55, 52, 57... hundreds of times an evening): the readings were not
  smoothed. `slider.c`, ~80 ms behind the hand.
- DEMO follows the VOLUME slider.

## SELECT under a playing loop (2026-12-22)

- The beat started at the press, at its own tempo, so it ran apart from the loop. Now it waits for the loop's next bar line
  (`rhythm_align_bar`) and plays at the loop's tempo (`rhythm.loop_bpm`), also a beat made at another one, until it stops.
- The loop keeps the bar it was closed with (`looper.bar_us`, `looper_bpm`): the grid follows whatever runs now, so it can't
  be asked later. Recorded with no beat and no metronome it has none: SELECT starts at the press, as before.
- With a stopped loop a new beat has its own tempo (the next song's). A playing deck's tempo and place go first. The tempo
  knob on RADIO, once the loop has stopped, gives the beat its own tempo back.

## The key scan, measured (2026-12-22, `6db6dd6`)

- It ran every 6.6 ms, not 2. A `PASS` line after each `STATS` now says where a pass goes, average/worst us per part
  (`stats_lap`). Idle, before: keys 2890, the ADC's 4 inputs 835, the ADS1115s 816, the rest ~450, then the 2 ms pause.
  No single cause.
- Now the ADC inputs are read by their own task on core 1 (`adc_task`), one ADS1115 takes its step a pass, and the pause is
  1 ms: every 4.2 ms idle, ~4.8-5 with the beat, metronome and playing; the longest gap 8 ms (before: 10 with the beat, 8 idle).
  Debounce is still 3 scans, so ~12-15 ms, not ~20.
- The 22 ms gaps with the beat on from November were already gone before this. What still stalls: RESET, ~30 ms, a burst of
  messages and log lines; left alone.
- **Tried and dropped:** a row's write and read as one I2C transaction (`i2c_master_execute_defined_operations`, with
  IODIRB and IPOLA written along for settling time). Every key read as pressed, cause not found, and it saved only 0.3 ms.

## The screen's values on the cable, for the tablet (2026-12-28, branch `screen-link`, flashed the same day)

- The tablet (`../galaxy-tab-p1000`) shows the piano's own screen: toy -> USB -> `piano_bridge` -> its sender, which compiles
  `ui.c` and draws the same picture. The Waveshare stays as it is.
- `ui_wire.c` (pure): `ui_state_t` as parts of at most 96 bytes, each its own packet; only what changed goes, all of the shown
  screen's once a second. **A new `ui_state_t` field goes there too**; another layout needs a new `UI_WIRE_VERSION`.
- `ui_link.c`: a task on core 1, 30 pictures a second at most, only while the bridge says HELLO. It sends a packet only onto
  an idle cable, so by calculation a note waits ~1 ms behind one at most (not measured on the toy).
- On the cable: `0xF6 len packet sum`, not `0xF5`, so never taken for MIDI. The bridge passes each packet on as UDP to
  127.0.0.1:21931; nobody listening is fine.
- Back: `KNOB +1`, `KNOB -1`, `KNOB press` to the bridge's port 21930 act like the Screen knob (a press on Layers mutes).
- Checked on the PC: `test_ui_wire.c` (every screen drawn from the packets is the same picture), `test/bridge_screen.py` (the
  real bridge, a fake toy: packets, notes and knob lines all come through).
- On the toy, idle: 118 bytes/s on Status, 650 on Spectrum (~12 pictures/s: as often as `tools/scope.py` sent then); a scan pass
  every ~4-6 ms as before, core 1 at 17-33%, `KNOB` lines turn the pages. Notes under real playing: not measured.

## All the screen's values, always (2026-12-28, branch `screen-link-all`, flashed the same day)

- The tablet gets a layout of its own with everything at once, so every part goes whichever page the piano shows: keys, layers,
  texts and the beat grid (with its step) on change, up to 30 a second; knobs and sliders at most 10; debug 1; all of them again
  once a second. The byte layout is the same, `UI_WIRE_VERSION` stays 1.
- The Spectrum's part is made by the bridge from `scope.py`'s line, not sent down the cable and back; only while the toy's
  packets come, and `scope_live` false once a second when `scope.py` is quiet.
- `beat_state` now runs every pass. `screen.c`'s `same()` compares debug, check and grid only on their own pages, or the
  Waveshare would redraw at every step of a beat it doesn't show.
- On the toy, idle: 340 bytes/s on the cable, core 1 at 16%, the scan pass 4.05 ms on average (3.93 before: `beat_state`), longest gap
  5 ms. The user playing with a beat and a recording (232 notes): no late note or slow key, core 1 up to 54%, longest gap 9 ms,
  apart from the known stalls: 52 ms at the start, 28-29 at RESET, and 24 when a loop closes (a burst of messages and log lines).
