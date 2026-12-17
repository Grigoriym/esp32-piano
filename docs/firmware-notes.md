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


## The S3 move, the wiring doc's old pin list, the matrices (full notes, moved 2026-12-17)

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
