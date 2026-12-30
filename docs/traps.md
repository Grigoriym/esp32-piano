# Traps: full notes

Moved out of CLAUDE.md on 2026-12-22, word for word: what happened, how it was found, what fixed it. CLAUDE.md keeps one
line for each. A new trap: the story here, the rule there.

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
  **Found 2026-12-23** (a CP2102 DevKit, garbled at every replug): the board runs all along (its uptime starts at the
  plug-in), only the PC's first opening of the port is garbled, both ways, so the toy never hears HELLO either
  (`not connected` in its log); a second opening is fine. The bridge does that when neither a whole frame nor a readable
  line came within 3 s of its first HELLO. It looked like a restart loop, and a supply fault was suspected first: compare
  the uptime in the log (`I (24521) midi_link`) with the kernel's `now attached` before blaming the board.
- **No sound after a replug though the toy log shows `note on`** (2026-12-23, fixed): the toy's message numbers start at 0
  again and the bridge dropped them as copies of the old ones, until the count passed the old one (it saw a restart only
  from 2000 back). It now forgets the old numbers when the toy's clock went back. `test/bridge_replug.py`.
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
  **256 crackles too under heavy CPU load** (2026-12-30, the system session: output ERR 2150 -> 2572 in ~10 min with the piano on; a
  Unity build at load ~34 without the piano: quantum 512, no new errors in ~25 s; the build with the piano on wasn't tested). Likely why: the piano's audio
  threads had no realtime priority (`ps -eLo pid,cls,rtprio,comm | grep -E 'data-loop|fluid'` showed `TS`, PipeWire's own `RR 20`; `ulimit -r` 0).
  Being tried: the user joined the `pipewire` group (rtprio 95 by `/etc/security/limits.d/25-pw-rlimits.conf`), in force after a
  reboot. Then check: the same `ps` with the piano on shows `RR`/`FF`. If it still crackles: period size 512 (~5 ms more on the keys, the user judges).

- **"No failures" from a test run that never started** (2026-12-22, the decks): `tools/test.sh | grep FAIL` in a shell
  without `$IDF_PATH` printed nothing, read as a pass; the next run's exit code showed no test had run. Same cause as
  2026-11-08. The scripts now source ESP-IDF themselves (`tools/idf_env.sh`); print the exit code anyway.

## Project rules, with the stories behind them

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
