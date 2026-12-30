# esp32-piano: new brains for a toy keyboard

## Concept
A Chicco toy keyboard (flea market, 2026-10-11) with an ESP32 that reads its keys and buttons and sends MIDI over the
USB cable; FluidSynth on the PC makes the sound (the PC stays the sound source, 2026-11-03). The toy's own sound chip is
out. The parts live in a stripped boom box next to it. The user makes simple electronic music (loops, layers, songs),
doesn't learn piano; quantizing and "making it easier" were declined, timing feedback is welcome.

Sibling projects (`../`): `esp32-desk-display` and `esp32-mukklet` (the
reference for code to lift: build setup, CI, host tests, WiFi, secrets),
`esp32-hw-checks` (bring-up tests: a new module gets checked there first).
The planning home is `../grappim-watcher` (ESP32 sphere, `docs/esp32/`).

## Where things are written
Keep this file short: rules, traps in a line, the current state. Stories, dates and measurements go in the files below.
| File | What |
|---|---|
| `docs/wiring.html` | **every pin and what goes on it**, a tab per ESP32 board (`BOARDS` in it = `main/board.h`: change both); update it in the same step as the wiring |
| `docs/cheatsheet.html` | what every button and knob does, the control names |
| `docs/riffs.html`, `docs/riffs-notes.md` | the songs page; what each song is, its capture |
| `docs/beats.html` + `docs/beats.json`, `docs/live.html` | My beats and the live piano roll, served while the service runs |
| `docs/firmware-notes.md` | full notes of each module, the link, the beat maker, the PC tools (newest section last) |
| `docs/traps.md` | the full story of each trap and rule below |
| `docs/key-board-notes.md`, `docs/MATRIX.md`, `docs/key-board-map.html` | the key board: read before testing keys or chords or opening the toy |
| `docs/boombox-and-tape.md`, `docs/boombox-base.html`, `docs/recorder-wiring.html`, `docs/tape-ideas.html` | boom box, tape recorders |
| `docs/tape-wiring.html`, `tape-in/`, `tools/tape.sh`, `tools/tape_listen.py`, `tools/tape_levels.py`, `docs/tape-levels.html` | the cassette deck: head, preamp, ESP32 to the PC; its firmware; the PC side; the levels page (http://127.0.0.1:21930/) (separate from the piano's page, the user, 2026-12-23) |
| `docs/screen-holder.html`, `enclosure/` | printed parts, `enclosure/pages/caliper.html` = sizes inside the toy |
| `docs/dj-desk.html` | how DJs use two decks, every Hercules control, how to put songs on the decks |
| `docs/how-scan-works.html` | the key scan and ghosts, animated |
| `docs/HISTORY.md` | old states, decisions, closed items |
| `archive/` | finished try-outs and dropped plans; nothing uses them |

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

## Rules for this project
- **Nothing irreversible without the user's OK**: no cutting traces, desoldering or drilling until they agree to that step.
- **Measure, don't guess.** Photos are not readings: pin labels, pad types and traces read off photos were wrong several
  times. Ask for a sharp straight-on close-up, or let the user draw the line on the photo.
- **Meter:** read the display in beep mode, don't only listen (black printed bars read ~280-300 Ω, silent). "0 Ohm" in a
  reply may be `0.L` (open): ask what it shows with the probes apart. A beep doesn't give a motor's polarity (DC volts
  while running do). Probe bare pads: the green coating insulates.
- **ESP32 on the toy's lines: toy batteries out.** Firmware only pulls lines low, never drives them high.
- **Print files: run the `enclosure-preprint-review` skill before handing over STLs**; a build page gets numbered steps
  with a picture each.
- Pages are local HTML, never published as artifacts.

## Build
ESP-IDF in C (no Arduino), **two boards, the target picks the pins (`main/board.h`): `esp32s3` = the S3, on the toy
now; `esp32` = the plain DevKit** (keep both building; CI builds both). `. ~/esp/esp-idf/export.sh && idf.py build`; fresh
checkout or another board: `cp main/wifi_secrets.h.example main/wifi_secrets.h` (fill in, gitignored) and `idf.py set-target
esp32s3` (it wipes `build/` and `sdkconfig`). Settings: `sdkconfig.defaults` + `.esp32` / `.esp32s3`. After changing
`sdkconfig.defaults`: `rm sdkconfig` and build again. `bootloader_components/` = the patched bootloader the old S3's XMC
flash needed (it changes nothing for other flash chips), copied from `../esp32-hw-checks/s3-selftest`; must match the IDF version.

**Flashing:** the `esp32-flash-verify` skill. Port: the one `CABLE` in `tools/pc_synth.sh` names (`/dev/serial/by-id/...`);
the `ttyACM` number moves (the S3 was `ttyACM2` on 2026-12-28, `ttyACM0` another board). The service holds it: `systemctl --user stop chicco-piano`
first, start it after. A flash **erases the loop on the toy** (capture it first if the user may want it) and a service start
**truncates `build-host/toy-serial.log`** (copy it first if a loop may be saved)
and **empties both decks**: ask before either. `idf.py flash` already resets: no esptool
call after it. The service starts after the boot, so its log often misses `App version`: the proof is esptool's `Hash of data
verified` + `Done`, `cmp build/esp32_piano.bin build/esp32_piano_flashed.bin`, and the hash in the `.bin` (`grep -a -c`). Give
the log ~5 s to be truncated before reading it, or it's the old firmware's.

**The four checks** (they source export.sh themselves if the shell hasn't):
`tools/test.sh`, `tools/format.sh --check`, `tools/lint.sh`, `tools/size_check.sh`. They can run side by side (~15 s). Judge by exit code, never by
`| tail` or an empty `| grep FAIL`; chain
`git commit` after them with `&&`. Format and lint only see tracked files: `git add` new ones first. CI runs them on every
push (https://github.com/Grigoriym/esp32-piano, public). `looper_tick` and `check_screen` sit near lint's complexity limit
(40). `tools/piano_bridge.c` is formatted, not linted; `test/bridge_deck.py` and
`test/bridge_replug.py` run it against a fake toy (by hand, service stopped; it runs the built `build-host/piano_bridge`, so build that first as
`pc_synth.sh` does, or it tests the old one).

### Firmware (`main/`)
Logic is in pure files (no ESP-IDF includes, host-tested); `main.c` scans, logs and glues. Full notes: `docs/firmware-notes.md`.
- `matrix.c`: 8 rows x 8 columns through the MCP23017 (I2C 0x20), a scan every ~4-5 ms, debounce 3 scans, a possible ghost press is held back.
  **Diodes on keys 1, 5, 6, 7, 8, 30, 31, 32** (`matrix_diodes`; key k = row `(k-1)/8`, bit `(k-1)%8`; key 16 can't have
  one). The matrix tests use the real `matrix_diodes`. `keymap.c`: what each key and button plays.
- `looper.c`: starts at the first note, on its bar line when the beat or metronome runs; length rounds to whole bars; up to
  4 layers (channels 3-6, drums 10); a longer layer grows the loop (up to 8 passes); BLUE BIRD undoes a layer and the
  passes it added; RESET erases. A take holds 2048 events, the loop 4096; the log says `layer full` if dropped. `take.c`
  records the chicks' notes (echoes on MIDI 7, 8, 14, 15); Pump and Wide are settings a layer keeps.
- `rhythm.c`: SELECT's beat, a pattern per style button (`STYLES`, or the button's own). **Read a beat that plays through
  `rhythm_now()`, not `rhythm_style()`.** `steps` is the pattern (may be 32), `rhythm_bar_steps()` the bar. While a beat
  plays, a style button changes only the keys' sound. The riffs page's `BEATS` copies `STYLES`: change both.
- `beat_edit.c`, `beat_store.c`, `beat_line.c`: the beat maker (switch on RADIO: keys edit **the draft**, on no button;
  making or saving never changes a button). **A new drum changes `rhythm_beat_t`, so the beats in flash**: read the old
  layout too (`nine_t`).
- `fx.c`: the chicks. CCs and programs on channel 1 are copied to channel 11 (Echo). A note two keys share (Chord) is
  counted: the synth ends every voice of a note at one off. Wide is CC 113, the synth makes the copies.
  `slider.c`: VOLUME and TONE, smoothed. `metronome.c`: channel 9, never recorded,
  its tempo is the beat's.
- `mixer.c`: the 10 plate knobs. **A loop layer keeps the levels it was recorded with** ("we shouldn't touch the
  recordings"); Drive/Keys/Filter/Reverb/Phaser moves in a take are recorded. Filter and Reverb are SF2 NRPNs, Drive CC 116
  Phaser CC 115 and Wide CC 113 per part (`tools/chicco_synth.c`), TONE CC 117 on channel 16.
- **The toy has no screen of its own since 2026-12-30** (`USE_SCREEN 0` in `main.c`; the tablet shows it all, the drawing code stays):
  `ui.c` (pure) draws, `screen.c` runs it on core 1 and holds the state for the tablet either way. **A new `ui_state_t` field also goes in `screen.c`'s `same()`.**
  Screens: Status, Play, Layers, Beat, Debug, Spectrum, Check.
- `ui_wire.c` (pure) + `ui_link.c`: the screen's values down the cable for the tablet (`../galaxy-tab-p1000`), all of them on
  every page. **A new `ui_state_t` field goes there too**; a changed byte layout raises `UI_WIRE_VERSION`. The tablet's service
  (`piano-tablet`) compiles `ui_wire.c` from this checkout at its start: **firmware and checkout must match**,
  so an unflashed change to it is made in a `git worktree`, and the checkout switches at the flash.
- `fireworks.c` + `dots.c`: the 32x8 matrix; `DOTS_IN_AT_TOP` / `DOTS_MIRROR` are guesses. `leds.c` + `strip.c`: 1-4 the
  layers, 5-8 the beat's count. `groove.c`: the beat's step grid. `desk.c`: the Hercules' buttons.
- `deck.c`: **the two decks** (Load A / Load B: the playing loop + beat goes to the PC at a bar line, the looper is empty
  again). The toy says when (`DECK  L|P|S ...` log lines with a checksum, on its clock); a playing deck sets everyone's
  bars and tempo (`rhythm.lock_bpm`, `deck_clock`), kept until nothing made to it is left.
- `midi_link.c`: MIDI in frames between the log lines, 921600 baud; the beat, DEMO and loop run 150 ms ahead with a send
  time, live keys play at once. `wifi.c` is off (`USE_WIFI 0`).
- In git only: BLE-MIDI `923500c`, 8x8 matrix `007f8a5`, line-pair finder `233c8c3`.

### PC side (`tools/`)
- `chicco-piano.service` runs `pc_synth.sh`: bridge (`piano_bridge.c`), synth (`chicco_synth.c`), `tone.py`, `scope.py`,
  `live_server.py` (http://127.0.0.1:21929/ and `/beats`). **On demand only, never enabled** (the user's call). Log:
  `journalctl --user -u chicco-piano`. App menu: `chicco-piano.desktop`. Paths are hardcoded to `~/proj/grappim/esp32-piano`.
- The bridge passes the toy's screen packets (0xF6 frames) and the spectrum on to 127.0.0.1:21931, for the tablet
  (`piano-tablet.service`, starts and stops with this one). Test: `test/bridge_screen.py` (service stopped).
- **Never block in the bridge's main loop** (it made the hiccups).
- `deck_player.c` (pure, `test_deck_player.c`): the decks. It keeps what the synth was sent and replays the loop's last
  pass, settings included, into ALSA ports 1 and 2 = synth channels 17-32, 33-48. The desk's faders, EQ and crossfader go
  from the bridge straight to the synth's strips (`strip_block`), not to the toy; up and flat until first moved.
- `chicco_synth.c` renders each part apart (Drive, Phaser per part); at 0 it equals `fluidsynth`. `-F out.wav song.mid`
  renders offline. SoundFonts: `gen_edm_kit_sf2.py` (kit 30), `gen_growl_sf2.py` (program 38), `gen_cat_sf2.py` (off the
  buttons, kept at the user's ask).
- **Songs:** "save my song" = the `save-song` skill, a riffs-page piece. After changing a piece: `render_riffs.py "#20"`;
  after changing a chord or `matrix_diodes`: `check_riff_chords.py`.
- **Save a song before Load A / B**: loading empties the looper, and the deck's song isn't stored anywhere.
- Beats: commit `docs/beats.json` when it changed; after changing `beats.html` run `test/beats_page/run.sh`.

## Traps (stories in `docs/traps.md`)
**Look at the Check values first (on the tablet, the toy has no screen) when "something is off".**
- **No sound, but the matrix reacts:** the audio sink (`pw-top -b -n 2`, `pw-link -l`), then `aseqdump -p "Chicco Piano"`.
- **No sound and an empty toy log after swapping the ESP32:** `CABLE` in `tools/pc_synth.sh` names one board's USB serial number
  (all CP2102 DevKits share `0001`: a second one plugged in, e.g. the tape's, clashes).
- **Every key pressed, `GHOST?` with all 64:** the MCP23017's registers; unplug the USB cable.
- **Nothing on I2C answers:** a shared wire, not a module; unplug the newest branch first.
- **A knob jumps mid-range at both ends:** its ADC pin floats (wire or joint). Wire a pin before flashing code that reads it.
- **Toy log empty after a flash:** the app isn't running; stop the service, `tools/serial_log.py`, start it.
- **Toy log is junk (mostly 0xF8):** the cable came up garbled (the first opening after a plug-in). The bridge opens it again by
  itself after ~3 s since 2026-12-23 (`no sense from the toy` in the journal); if not, restart the service.
- **Log stops after `sleep_gpio`, no MIDI:** the cable is in the S3's `USB` port, it goes in `UART`.
- **A button pressed during a test can make the toy quiet:** RESET restores the defaults.
- **A recording plays back wrong:** `tools/loop_check.py record`, ~20 s (background, no `| tail`); it doesn't know mutes. Add
  each new recording bug to `test_take.c` from its capture.
- **What the user played: capture it (`arecordmidi`, `tools/midi_dump.py`), don't guess.** Keys and layer settings are in
  the toy log.
- **MIDI to FluidSynth:** render before building on it, also when only the way of sending changes, with the user's own
  notes and the beat out. CC74 does nothing, CC91 is inaudible; an NRPN goes out whole every time (99, 98, 38, 6).
- **A bad SoundFont falls back to FluidR3 silently** (e.g. an odd-length INFO string): see the journal.
- **FluidSynth's period size sets the whole desktop's quantum:** not below 256. **All PC sound crackles under CPU load with the piano on:**
  do its audio threads have realtime priority? (2026-12-30, fix not checked yet: `docs/traps.md`)
- **HELLO waits until the synth is connected**, or the toy's settings are lost; journal: `synth connected: saying HELLO`.
- **WiFi, if it comes back:** ufw drops UDP that isn't a reply, answer from port 21928; bursts lost their tail.
- **Tape: silence isn't a fix.** "The whine is gone" was the preamp without power: ask for its soft hiss first. A boost board that
  shares 5 V and ground with the amp whines past an output filter.
- **Pages:** `node --check` the script; headless Firefox with a fresh `--profile` dir, `--no-remote`, `timeout 40`; clamp an
  animation's first frame time (`Math.max(now, t0)`), Chromium's can be before load.

## Now
Keep one current state here; when a new one is written, the old one moves to `docs/HISTORY.md`.

**State 2026-12-28 (next session starts here).** The toy (the ESP32-S3, Hardware below) ran `ca398a8`: as on
2026-12-24, and it sends all the screen's values to the tablet, which shows them in a layout of its own. The user played on it with a
beat and a loop: "ok", log clean, and is happy with the tablet. Story: the last two sections of `docs/firmware-notes.md`; the state before: `docs/HISTORY.md`.
**2026-12-30: flashed `75e2083`** (`USE_SCREEN 0`, else the same). ADS1115 #2 (`0x49`: Beat, Keys, Filter, Reverb) had stopped answering; after the flash it
answers, dropped out 6 times for a moment, then quiet; "fixed" (the user), cause not known. If the four die together again: its wires first (`grep ads1115` in the toy log).
**The cassette deck: done for now (the user, 2026-12-24).** head -> preamp -> `D34` of its own DevKit (`tape-in/`) -> USB -> the PC's speakers;
wiring: `docs/tape-wiring.html`. It starts and stops with the piano service (`tape-listen.service`, 2026-12-29); alone: `tools/tape.sh`, `tools/tape.sh stop` (before flashing `tape-in/`). A bit dull: PLAY rests early,
the user keeps it so. No tape: hum -47 dB, loudness -48 dB. **The isolated B0515S-1W is here (5 pcs, 2026-12-30), not wired:** it replaces the preamp booster (measure its
output first); read the levels page again (2026-12-24 on USB only: loudness -36 dB, a whine). **No PeakTech any more: the ESP32 powers it all** (the user, 2026-12-29).
Seen in the log, not fixed: loud music hits the ADC's end now and then (27 of 918 loud seconds; a voltage divider at `D34` would help).
The user is still watching the belt path. Story: the end of `docs/boombox-and-tape.md`.
**Not yet judged by the user:** VOLUME and TONE since they're read on core 1 (not moved in the test), a deck with a Wide
layer, Song #13's hopping bass (keys alternating 1 8 1 8), Rumble, Beat tempo on RADIO, putting a
beat on a button, key 31, the undo fix (BLUE BIRD), the five new beats by ear, Song #12's Pad and Hook, a layer longer than
the loop growing it, `docs/live.html`.
**The project's future (2026-12-30, the user is thinking):** not sure about the tape (sounds bad, no clear use with the piano): don't push its wiring.
Offered: saved songs back on the toy or a deck (first), the tape as a sampler (later).
**Offered, not answered:** Pump following the kick's real hits, a strength for Pump, Pump in the riffs clips; a lesson page
that builds a beat step by step with sound (steps as boxes in a row); later effects Crush, Echo amount.
**Decks MVP (2026-12-22, the user's idea: make song B while the desk plays song A; everyone hears both for now):** built,
flashed. The user loaded A and B (4 bars each, 124 bpm) and was given the mix steps (EQ, bass swap, crossfader, ▶‖):
"seems fine", no details on single controls. Steps: `docs/dj-desk.html` part 4. Later: song B in the headset
only, saved songs on a deck. Known limits: `docs/firmware-notes.md`, "The two decks". Two bass lines gave nothing to mix: the
decks need different jobs (A drums + bass, B a part from key 10 up, no beat).

- **Style buttons** (all EDM: A natural minor, 7 keys an octave, key 1 = A1; RESET gives the chromatic piano): SLOW ROCK
  techno 130, ROCK dubstep 140 (growl), NEW AGE breakbeat 124, DISCO `MONDAY` "Eighties" 130, MARCH industrial 150, WALTZ
  broken toms 132, SAMBA Detroit cowbell 128, BLUES minimal 125 (SELECT's beat before any button).
- **Beat maker keys on RADIO:** 1-16 steps, 17-26 the drum, 27 nothing (a gap), 28 the other bar, 29 save to the PC's list,
  30 undo, 31 copy the style button's beat, 32 empty.
- **Control names, one set everywhere** (cheat sheet's Names section): plate knobs Beat, Keys, Filter / Reverb, Pluck,
  Glide, Release / Tremolo, Drive, Phaser (on RADIO: Beat tempo); boom box VOLUME (master), TONE, TAPE/RADIO switch, Screen
  knob; VOLUME +/- = Metro volume. Older notes' click / metro / pot N are out of date.
- **Playing suggestions use the fixed template** (memory suggestion-template).
- **Chicks** (switches; the user's numbers, 1-4 top row from the left, 5-8 bottom, 8 at the BLUES end): 1 Echo, 2 Chord,
  3 Octave, 4 Arp, 5 Pump, 6 Gate, 7 Sub, 8 Wide.
- **Loudness:** the synth's gain is 0.4 (at 1.0 held chords clipped, "croaking"). Measure with `pw-record --format f32
  --target chicco_tone_out` + `ffmpeg -af astats`.

**Hardware** (pins: `docs/wiring.html`; details: `docs/HISTORY.md`)
- **ESP32-S3** (board 2 of the new three, MAC `44:bd:8d:6d:82:a4`) since 2026-12-24, 3V3 ~3.3 V with everything wired. On it: the
  10-knob plate (2 on ADC1, 8 on two ADS1115s), the VOLUME and TONE sliders, the switch, the Screen knob. Temporary wiring.
- **The 32x8 matrix and the LED strip aren't connected, for a long time already** (the user, 2026-12-23): don't suggest or suspect
  them. If they come back: `docs/wiring.html` has their pins and 5 V (an S3 needs its `IN-OUT` bridge soldered).
- **Spare boards:** S3 board 1 (`14:c1:9f:ce:ca:5c`, fine), S3 board 3 (`44:b1:76:c4:a6:70`, its knobs stopped at 121-125), the ELEGOO DevKit
  (`70:4b:ca:4d:f0:1c`, on the toy 2026-12-23 to 24; since 12-25 the tape recorder's, `tape/` firmware). To swap: `set-target`, the wiring page's tab, `CABLE`. **Compare boards wired, with the
  service running for some minutes**: bare they all give 3.3 V. The three tests: `docs/HISTORY.md`.
- MCP23017 inside the piano, 4 wires out. The Waveshare 2" screen is off (the user, 2026-12-30): its pins (`docs/wiring.html`) are free.
- Hercules DJ Control MP3 e2 = the mixing desk, read by the bridge with libusb (`06f8:b105`), map in `main/desk.h`; since 2026-12-22
  its faders, EQ and crossfader mix the decks (before, the loop layers). Its
  buttons have symbols, not words (▶‖). Its LEDs are dark; CUE, SYNC, right pad 2 not tried.
- Tape: the deck plays through the PC (above); its DevKit is a diymore, CH340, MAC `b4:bf:e9:62:2b:e8`. The Freenove audio module is off it. Recording to the Nordmende from `tape/` works; the SL 53
  needs a belt.

## Open
- The S3 that was on the toy until 2026-12-23 (`cc:68:c7:97:ee:4c`) isn't erased: it may hold the WiFi password, erase it before it goes back.
- FluidSynth's file player runs ~0.13 s ahead after the first event: riffs clips may be off the playhead, not checked.
- Song #13's clip was rendered before Wide could be recorded: `render_riffs.py "#19"` would now add it (not done, not asked).
- Riffs clips don't play Pump; TONE isn't saved with a song. `save_song.py` drops a pressed note that is another's Chord
  3rd/5th at the same instant.
- An effect knob turned fast still floods the link.
- The toy log's `DOWN` / `UP` lines have no time, so a doubled note (key bounce, likelier since the faster scan) can't be told
  from a quick repeat: add the ms before looking into one.
- A loop recorded with no beat and no metronome has no bars: SELECT under it starts at the press, at the beat's own tempo.
- A song can't be put back on the toy, nor a loop saved on it (the beats' way down the cable could carry it).
- Seen once, watch for it: knobs jittering at rest (`tools/pot_watch.py`); "the 4th time cuts the beginning"
  (`loop_check.py`, then `pw-record`).
- The test 1N4148 in the `AB0` wire (2026-10-22): out or still in? Not confirmed; then fix `docs/wiring.html`.
- Homebox, each needs the user's OK: the boost boards (one of 10 went bad; 4.7 V in gives 6.0 V out, 5.9 V with the motor on), the TA7668 preamp (not in it), the Freenove audio module (its input pins are `L G R G`, the entry says L/G/R), the toy entry (cut trace, the diodes, board sizes), the WROVER's port (`/dev/ttyUSB0`,
  CH340), the 1.69" TFT (blank with CS on GND, SPI mode 0), the Hercules (not in it).
- Low value: read the main board's marking (`9105C`, photo only) and the button domes when the toy is open.
- Ideas for later: the toy's own LED as a recording light, a custom key board with 32 diodes (both in `docs/HISTORY.md`).
