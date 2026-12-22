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
    `fx_setup`). `send_midi` copies every CC and program on channel 1 to channels 11-13 (Echo 11, Wide 12-13).
    **Chick numbers are the user's**: 1-4 the top row from the left, 5-8 the bottom row; chick 8 is at the BLUES end.
    Bottom row of every screen shows their initials, cyan while on.
  - `take.c`: the looper records the chicks' notes (Echo's repeats on the layer's own echo channel `LOOP_ECHO_CH`:
    MIDI 7, 8, 14, 15 for layers 1-4). Not Wide (channel-wide copies).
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
- **Every key reads as pressed, `GHOST?` lines with all 64, no sound = the MCP23017's registers, not a wire**
  (2026-12-19, after a flash): a reset of the ESP32 didn't fix it, unplugging the USB cable did (it cuts the chip's
  power). I blamed the 3V3 wire; the user hadn't touched it. Likely the input-invert register (IPOLB): real presses
  logged `UP` first. `mcp_init` now sets IOCON and IPOL too; the stuck state was not reproduced to prove the fix.
- **Nothing on I2C answers (MCP23017 and both ADS1115s) = a shared-bus wire, not a module** (2026-12-14, after moving
  the MCP23017 into the piano): unplugging the piano's 4-wire lead changed nothing, so the fault was at the ESP side;
  the user fixed a wire there. Unplug the newest branch first to split the bus.
- **Matrix reacts but no sound = check the audio sink first** (2026-11-09): the synth got every note, PipeWire sent
  FluidSynth to the G733 headset (the default sink) and that sink wasn't running. `pw-top -b -n 2` (FluidSynth's sink at
  rate 0 = nothing plays), `pw-link -l | grep -A2 -i fluid`, then `timeout 20 aseqdump -p "Chicco Piano"` (the client number changes at a service start) for what arrives.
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
- **Nothing at all from the toy after a flash (`toy-serial.log` 0 bytes) = the chip isn't running the app** (2026-12-20, after
  an extra `esptool chip-id` right after the flash; likely left in flashing mode, not proven): stop the service, reset it with
  `tools/serial_log.py`, start the service. `idf.py flash` already resets: no esptool call after it.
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
  be assumed; copy the log before restarting if a loop may be saved. Waiting for a line after a restart can match the old
  log (2026-12-19: it showed the previous build): wait for `App version` with the new hash. **Flashing erases the loop on the toy**
  (RAM only): capture it first if the user may want it.
- **Working on the key board or testing keys/chords** (toy open, a dead key, a ghost, a diode, meter readings on
  the board): read `docs/key-board-notes.md` first. Its traps: open back shell = flaky chords, recheck every key after
  handling the board, hard-press keys are the board's seating, black bars read ~300 Ohm in diode mode, chord tests with
  `aseqdump` alone (key = note - 52 at the default octave).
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
  motion at 6-10 Hz). **FluidSynth glides (CC65) only between overlapping notes by default**: `chicco_synth.c` sets each-note mode.
- **Every button is live**: a press of VOLUME− (or a style button) during a
  test can make the toy go quiet. RESET restores the defaults.
- **A bad `cat.sf2` fails silently** (until 2026-12-19 `pc_synth.sh` threw FluidSynth's output away; now look in the
  journal): the program falls back to FluidR3's (19 = organ). 2026-10-31 that happened with an odd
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
Full text of each, and the ones since superseded (the amp and NiMH plan of 2026-10-17, the 1.69" TFT, the printed box
of 2026-10-30, WALTZ as the Balkan button): `docs/HISTORY.md`.
- 2026-10-11: the toy's sound chip is out of the loop (its daughterboard desoldered and bagged); the ESP32 reads the
  key lines itself at 3.3 V.
- 2026-10-12/13: direction A first (MIDI to FluidSynth + `FluidR3_GM.sf2` on the PC). WiFi instead of BLE (the user's
  call: BLE dropped and popped notifications); custom UDP + a PC bridge for a fixed ALSA port. Since 2026-12-14 the
  USB cable alone.
- 2026-10-22: the 16 key lines go through an MCP23017 (I2C), freeing the pins.
- 2026-11-03: the PC stays the sound source (no on-chip synth); fix the link instead.
- 2026-11-03: the user makes simple electronic music (loops, layers, songs), not learning piano. Making parts easier
  (quantizing, an on-the-beat bass) declined: "no need to make it easier"; timing feedback is welcome.
- 2026-11-26: the parts live in the stripped boom box (`docs/boombox-and-tape.md`), not a printed box.
- RESET and boot give full volume (127), the user's ask.

## Next step
Keep one current State here: when a new one is written, the previous moves to `docs/HISTORY.md` (this file is
loaded every session; it was 127 KB before the 2026-12-17 split).

**State 2026-12-20, afternoon (next session starts here).** All flashed (`a6d01dc`), committed and pushed. Done since noon:
the Phaser on the old Metro tempo knob (the user, on hearing it: "seems nice"), Song #13 (in the mood of Smalltown Boy) and
Song #14 (three layers, saved one at a time as the user built it). **Not yet judged by the user:** the hopping bass suggested for Song #13 (keys
alternating 1 8 1 8 ..., the user: "closer to that"; saved with both keys held), Rumble by ear, Beat tempo on RADIO, putting a beat on a button, key 31,
the undo fix (BLUE BIRD), the five new beats by ear, Song #12's suggested Pad and Hook. **Offered, not answered:** Pump following
the kick's real hits (now it dips on every beat, so on the breakbeat and dubstep it isn't on the kicks), a strength for Pump, Pump in the
riffs clips; a lesson page that builds up one beat step by step with sound (the user: making beats "is a huge topic which I
don't know"; explain steps as boxes in a row, "all 16" and "between the kicks" weren't clear). **The DJ desk topic waits for
the user** ("I will notify about DJ"): how DJs use two decks in general, then each control of the Hercules and what it could do
for the piano; simply first, a local page.
- **Style buttons (every one EDM mode: synth, A minor, EDM kit; `k->edm` set by a style button, cleared by RESET,
  which gives the chromatic piano):** SLOW ROCK techno 130, ROCK dubstep 140 (growl), NEW AGE breakbeat 124 (was
  MARCH's), DISCO `MONDAY` "Eighties" 130 (the user's "something like Blue Monday", pick A of `build-host/audition/monday/`),
  MARCH industrial 150, WALTZ broken toms 132, SAMBA Detroit cowbell 128, BLUES minimal 125 (SELECT's beat before any
  button). From `build-host/audition/techno/` (D dub techno left out). The cat, accordion, marimba, e-piano and their
  beats left the buttons. A pattern may be 32 steps (MONDAY): `steps` is the pattern, `rhythm_bar_steps()` the bar for
  looper/groove/metronome/dots. The screen says `Button` + plain words (`rhythm_title`, "Synth", "Dubstep bass").
- **Control names, one set everywhere** (cheat sheet's Names section, Check screen, log, replies; memory
  control-names): plate knobs, rows 3-4-3: Beat, Keys, Filter / Reverb, Pluck, Glide, Release / Tremolo, **Drive**,
  **Phaser** (on RADIO: Beat tempo); boom box VOLUME slider (master), TONE slider, TAPE/RADIO switch (notes / beat maker), Screen knob. **VOLUME +/- =
  Metro volume** (8 steps, header `Metro volume N%`). The Drive knob is GPIO2, Phaser GPIO1 (Metro tempo until 2026-12-20). Older notes saying click / metro / pot N / "Metronome: volume knob" are out of date.
- **Check screen:** the knobs laid out as on the plate (name over level), then VOLUME/TONE/switch, the last press or
  Screen knob move, the I2C chips. **Playing suggestions use the fixed template** (memory suggestion-template): chicks
  ON only, all 10 knobs with a 0-127 number in the plate layout, keys per bar.
- **Chicks (all switches):** 1 Echo, 2 Chord (key + A minor 3rd and 5th, `fx_chord`), 3 Octave, 4 Arp, 5 Pump (Keys
  CC11 x `fx_pump_level`, 20% on the beat, back by 70%; a layer closed with it keeps pumping: `looper.pump`,
  `layers_pump`), 6 Gate (held keys sound in the first half of each 16th only), 7 Sub (root an octave down), 8 Wide.
  Screen letters `E C O A  P G S W`. Hold, Rise, Tape, Stutter are gone.
- **Drive is per layer since 2026-12-19** (the user: "otherwise no uniformity"; before, on the whole PC mix):
  `tools/chicco_synth.c` replaces the `fluidsynth` program: FluidSynth's library rendering each MIDI channel apart
  (16 audio + 16 effects groups), summed per part (live keys + chick channels, DEMO, each layer + its echoes), a tanh
  per part, then mixed. Drums and metronome stay clean. CC 116 on the part's own channel; a layer keeps its Drive
  and Drive moves in a take are recorded (`LOOPER_POTS` 4). CC7/CC11 act after the tanh, so faders and Pump still work on
  a driven layer. At Drive 0 it equals `fluidsynth`'s output within 1 LSB. `-F out.wav song.mid` renders offline
  (`render_riffs.py` uses it). No FluidSynth headers installed: the prototypes are in the file. A layer's `fx.drive` in
  the riffs data; songs #15-#17 have the old song-wide `drive` (ffmpeg tanh). Testing a filter-chain (TONE) without the
  speakers: copy the conf with renamed nodes and
  `node.autoconnect = false` on its output, `pw-play --target <sink>`, `pw-record --target <sink>_out`, set controls
  with `pw-cli s <id> Props '{ params = [ ... ] }'` (id from pw-dump; pw-cli ls Node grep missed it).
- **Phaser (2026-12-20, the user's ask: "the tempo is decided by the rhythm"):** the last plate knob, CC 115 per part in
  `tools/chicco_synth.c` after Drive (6 all-passes, 250-3500 Hz, 0.27 Hz, right side a quarter sweep behind; at 0 bit for bit
  the old sound). Kept per layer, moves in a take recorded (`LOOPER_POTS` 5). After RADIO it keeps its level until the knob is
  turned (`mixer_radio`, `phaser_waits`). Flashed `a6d01dc`. Offered as later effects: Crush, Echo amount.
- **Clipping:** the user's "harsh, croaking" held chords were the PC's output at +6.3 dB over full scale; FluidSynth's
  `-g` went 1.0 -> 0.4 (`pc_synth.sh`, `LIVE_GAIN` in render_riffs). Measure with `pw-record --format f32 --target
  chicco_tone_out` + `ffmpeg -af astats` (s16 clips the overshoot away). An offline re-render of a mid-session capture
  can't judge levels (no programs/CC7 in it).
- **Saving songs:** `save_song.py` pairs a press only with a note that key plays (the loop's own notes are logged during
  a take: chords came out 17+19+19), takes Chord's/Sub's/Octave's notes out (`render_riffs.voices()` adds them back),
  and keeps the song-wide `beat_level`. The riffs page shows all 10 knobs per layer in the
  plate layout (`PLATE`); older songs show "not saved" for Beat. Song #11 is four layers now.
- **The four checks gate a commit:** chain `git commit` after the checks with `&&`, don't read the numbers and commit
  in the same call (2026-12-17 a commit went out with lint 1, cognitive complexity over 40 in a function that grew;
  split it). `looper_tick` and `check_screen` sit near that limit.
**Open from 2026-12-17 (the DJ desk day):** the cheat sheet lacks the desk; DEMO's channel (MIDI 2) is not under the master volume (`send_volume` skips it);
the desk's LEDs are dark (OUT endpoint 0x03, not tried); the desk's CUE, SYNC, right pad 2, BASS knobs and crossfader
not tried by the user; a layer longer than the loop growing it (`2c22831`) not yet tried by the user.
**Hardware now (2026-12-17; full detail in `docs/HISTORY.md`):**
- **Hercules DJ Control MP3 e2 = the mixing desk.** Buttons have symbols, not words (PLAY is ▶‖; the user didn't find
  "PLAY"). USB `06f8:b105`, not a MIDI device on Linux: the bridge reads it with libusb on endpoint 0x82 (3-byte MIDI
  messages as in Mixxx's `Hercules-mp3e2-compat.js`) and writes `DESK ss dd dd` lines down the cable; `main/desk.c`,
  map in `desk.h`, `main.c` `desk_poll`. Tried and working: right pad 1 = beat, ▶‖ = RECORD, left volume fader =
  layer 1's level, left pad 1 = mute at the bar, jog = bend on live keys. Free: pads 5-8, right pads 3-8, mid/high
  knobs, pitch encoders. Tempo on the jogs left out (a loop's length is fixed). Not in Homebox (offered).
- **MCP23017 inside the piano** (flat in the back shell, 16 lines soldered, the toy's `VSS` on its `GND`), 4 wires out.
  Temporary wiring in the boom box. All 10 plate knobs read (rows 3-4-3, see Control names above); KY-040 on 16/17/18.
- **WiFi off since 2026-12-14** (`USE_WIFI 0` in `main.c`, the user's ask: the chip ran warm): MIDI over the cable only.
- **Screen: Waveshare 2" ST7789VW 240x320**, same pins, BL on 3V3; landscape since 2026-12-16 (canvas 320x240,
  `swap_xy`, `FLIP_180 1` upright in the holder, `UI_LEFT` 14). Holder printed and on the piano in the red plate's place
  (`enclosure/screen/holder.scad`, `docs/screen-holder.html`: every measurement S1-S14, P1-P8).
- **Boom box control block:** two log-taper slide pots and the TAPE/RADIO switch (lugs:
  `docs/teardown/boombox/2026-12-16-*-lugs.jpg`, `docs/wiring.html`): front slider = **VOLUME** on GPIO 8 (wired
  backwards, flipped in `bbox_read`), the master (CC7, `keymap_set_volume`); back slider = **TONE** on GPIO 9, a DJ
  filter on the PC (CC 117 ch 16 -> `tools/tone.py` -> `tools/tone.conf`'s `chicco_tone` sink, low-pass at the bass end
  down to 150 Hz, high-pass at the treble end up to 2.5 kHz; tone.py keeps FluidSynth linked with `pw-link`, since
  `pw-metadata` didn't move the stream; `pc_synth.sh` restarts it if it dies). Both straightened in `bbox_straight`
  (the log's `raw` is before it). Switch on GPIO 14: RADIO = high, TAPE = low. KY-040 in the old band selector's hole
  (a folded paper under it keeps its click).
- **The S3 has two USB ports: the cable goes in `UART`** (CH343, `1a86 USB_Single_Serial`). In the native `USB` port
  the log stops after `sleep_gpio` and no MIDI comes over the cable. Check `udevadm info -n /dev/ttyACM0`.
**The boom box and the tape recorders** (2026-11-21 to 2026-12-06; full notes `docs/boombox-and-tape.md`, page
`docs/boombox-base.html`): the piano's parts live in a stripped "Tokyo Flipper TR-404AL" boom box; its old electronics
are out, the cassette mechanism stays. The knob base and the 10-pot plate are printed and fastened with M3 brass
inserts. Plan, not started: tape head -> TA7668 preamp -> the S3's ADC -> streamed to the PC over the cable. Recording
to tape from an ESP + PCM5102 into the Nordmende MC 3060's `MIC` works (`tape/`, `tools/tape_play.py`,
`docs/recorder-wiring.html`); the SL 53 needs a belt.
**Older states (2026-10-13 to 2026-11-11)**, milestone 4 notes and the key diodes: `docs/HISTORY.md`. The facts still
in force from there:
- **Diodes (1N4148) on keys 1, 5, 6, 7, 8, 30, 31, 32** (`matrix_diodes`; key k is row `(k-1)/8`, bit `(k-1)%8`).
  **Key 16 has none** (no copper carries 16 alone). Rule: diode in the bottom comb's own stretch, before another key's
  line joins it, stripe toward the pad. Chords that still ghost and the per-key findings: `docs/HISTORY.md` (diodes)
  and `docs/key-board-map.html`.
- Milestone 4 steps: `archive/docs/MILESTONE4.md`. Measurements inside the toy: `enclosure/pages/caliper.html`.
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
- **FluidSynth's file player runs ~0.13 s ahead after a song's first event** (2026-12-20, measured in the beat kit's clip:
  hits at 1.37, 2.87 s instead of 1.5, 3.0). The riffs clips come from the same renderer, so after their first hit they
  may be 0.13 s off the page's playhead: not checked, not fixed. Sliced clips: leave room before each hit.
- Riffs clips don't play Pump (render_riffs); TONE isn't saved with a song. Pump sends CC11 in steps every 25 ms: if the
  user hears a zipper, smooth it (smaller steps or a faster rate). `save_song.py` drops a pressed note that happens to be
  another pressed note's Chord 3rd/5th at the same instant (heuristic). The cheat sheet still lacks the Hercules desk.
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
- **Pots jitter at rest** (2026-11-04/05, then not seen): a board restart cleared it each time; suspect, not proven,
  the LED strip's current on the shared 3V3/GND. `tools/pot_watch.py` flags it. Full log: `docs/HISTORY.md`.
- **"Plays 3 times normally, the 4th time cuts the beginning"** (2026-11-07): MIDI showed nothing wrong; next time
  `tools/loop_check.py record` first, then `pw-record` the sink. Details: `docs/HISTORY.md`.
- No way to put a saved song back on the toy (asked 2026-12-20, "just asking"): the looper would need to take in a
  ready-made loop; the beats' way down the cable could carry it.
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
