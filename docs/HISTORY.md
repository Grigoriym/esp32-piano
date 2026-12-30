# Session history

Moved out of CLAUDE.md on 2026-12-17. Older "State ..." logs, newest first. Read when an old decision or measurement matters.
The sound try-outs it names (`build-host/audition/`) were deleted 2026-12-22.

## State of 2026-12-24 (moved 2026-12-28)

**State 2026-12-24 .** The toy is on a new ESP32-S3 (Hardware, below): the user
played on it, all works. The firmware does the same as `6db6dd6` (SELECT on a playing loop's bar line, the
faster key scan; before them Wide kept by layers and decks, smoothed sliders, DEMO under VOLUME). A layer with Wide sounds
like the live keys (the user). SELECT's bar line: "seems ok" (the user). The faster scan: the user played on it, no complaint,
log clean.

## Three new S3s on the toy (2026-12-24)

N16R8 boards with an AMS1117. Bare, piano firmware: 3.3 V each; self-test and LED passed on all. Then each one wired to the toy, PC's USB:

| Board | 3V3 wired (the user) | Knobs on the ADS1115s, service running |
|---|---|---|
| 1 `14:c1:9f:ce:ca:5c` | 3.283 | 127 first, 124 after some minutes |
| 2 `44:bd:8d:6d:82:a4` | "3.3 +/-" | 127 at the top (the user); not one step of change in 3 min of playing |
| 3 `44:b1:76:c4:a6:70` | 3.2 (3.3 on a phone adapter) | 121-125, 125-126 on the adapter |

A small screen flicker on 1 and 3, none seen on 3 with the adapter. Board 2 stayed. A reading just after a reset is higher than one with the
service running, so compare only like with like. Not measured: the 5 V that reaches the regulator.

## The S3s sent back (2026-12-23)

The S3 on the toy (`cc:68:c7:97:ee:4c`) was to be replaced by one of a new 3-pack (Binghe). With `9c:96:d5:e7:d9:b8` wired in, the plate knobs
stopped at 120 (the ADS1115s measure real volts, `ADS_FULL` is 3.242 V) and the screen flickered on key presses: its 3V3 pin gave 3.04 V.
Bare boards, V on 3V3, phone charger / PC's USB: `f8:5b:1b:93:1c:44` 3.348 / 3.347 (3.349 with the piano firmware), `f8:5b:1b:93:2b:1c`
3.260 / 3.117 (piano firmware), `9c:96:d5:e7:d9:b8` 3.314 / 3.194 (blank). All three passed the self-test, which can't see the supply. All erased, the
pack goes back whole. The plain DevKit in their place gives 3.312 V wired: knobs at 127, no flicker.

## CLAUDE.md's Next step, Milestones and Decisions as of 2026-12-20 (moved 2026-12-22)

Word for word; "next session" and "now" in it mean 2026-12-20.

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

### Milestones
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

### Decisions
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

## 2026-12-19 and 2026-12-20

2026-12-19: Drive per layer (the user: fine), the stuck key chip fix, BLUE BIRD takes back the passes a layer added, Song
#12 saved (with a suggested Pad and Hook), the beat maker; held chords no longer croak (the user, "seems fine").
2026-12-20: the beat maker's keys changed a style button's own beat until the user asked that making or saving one never
touches the buttons: RADIO got the draft. Its keys moved twice the same day: first save on 27 and Rumble on 28 ("puzzling"),
then drums 17-26, a gap on 27, 28-32 the rest. Beat 1 in the list was saved empty (key 32, then save): the toy now refuses that.

**State 2026-12-20, noon.** All flashed (`e71972f`), committed and pushed; the user pauses here
and will return to it. Done today: the My beats page and its list, Rumble, the Metro tempo knob for the beat being made, RADIO making a beat
of its own (the draft), the keys regrouped with a gap. The user made and saved their first beat on the keys. **Not yet
judged by the user:** Rumble by ear, the tempo knob, putting a beat on a button, key 31. **Offered, not answered:** a lesson page that builds
up one beat step by step with sound (the user: making beats "is a huge topic which I don't know"; explain steps as boxes
in a row, "all 16" and "between the kicks" weren't clear). **Still from before:** the undo fix (BLUE BIRD), the five new beats
by ear, Song #12's suggested Pad and Hook. **The DJ desk topic waits for the user** ("I will notify about DJ"): how DJs
use two decks in general, then each control of the Hercules and what it could do for the piano; simply first, a local page.

## 2026-12-14 to 2026-12-17 (full detail)

**State 2026-12-17, night.** All flashed (`dac22e7`); the PC side (service, riffs page,
save/clip tools) is newer, nothing more to flash. **Not yet heard or judged by the user:** the five new beats, the new
chicks (Chord, Gate, Sub; Pump only on Song #11), Drive by ear, FluidSynth gain 0.4 against the clipping rasp (the
VOLUME slider was at 0 when it changed). The DJ-desk topic is still open: **the user wants to learn how DJs use a
two-deck controller** (two tracks, mixing and switching between them) **and what that could mean for the piano**:
explain it simply first (a local page if it gets visual), then propose.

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


## 2026-10-13 to 2026-11-11, incl. milestone 4 and the key diodes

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
- Layout sketch (`archive/enclosure/pages/layout-sketch.jpg`, drawn from those
  numbers): amp under the speaker, ESP32 mini above the battery box, a short
  I2S + power bundle between them. Amp is 11.13 tall with its upright
  headers: solder wires to the pins (a Dupont plug adds ~14), or unsolder the
  headers (the user is fine with that).
- The old chip board's tabs sit in slots, not holes; its pads are 2.52 apart
  (1st to 8th 17.63), so an 8-pin 2.54 header strip soldered onto each slot
  pad group is 0.15 off over 8: fine. Replaces 17 loose wires.
- **Milestone 4 steps: `archive/docs/MILESTONE4.md`**, one at a time, ticked with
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
  box. The draft is in `archive/enclosure/README.md`; the user builds the cardboard mock-up
  (`archive/enclosure/cardboard.py`, the notch is cut by hand) and tries it behind the toy.
  Soldering the 16 lines to the MCP23017, the 4-wire cable and the move to the mini
  come after. The amp is set aside (the user: "forget about the amp for now").
- **State 2026-10-22 (end of session):** the 16 toy lines run through the
  MCP23017, every key checked by the user; the amp passed its check on the
  WROVER. Next: the amp on the piano (wire it per `docs/wiring.html`, then
  milestone 4 step 4: I2S + a synth voice), then the NiMH batteries (step 1,
  the buck-boost, still to be bought).
- **The amp:** tested 2026-10-22 in `esp32-hw-checks` (tone plays, see
  `archive/docs/MILESTONE4.md` step 2); on the piano: next (pins free since 2026-10-22). Chips printed on the board: ES7148 (DAC) + PAM8403 (amp);
  speaker outputs are headers `L+ L- R+ R-` (read off a sharp photo; the
  Homebox `Pins` field lists only the I2S/line pins). PAM8403 outputs are
  bridged: the speaker goes on `L+`/`L-`, neither to GND. VCC 3.3-5 V per the
  board, so feed it from a regulated rail, not straight from the batteries.
- Deferred: where the chip slot lands under the back shell (decides wire
  length; check by holding the back shell over the front one). Firmware
  updates with the case closed (OTA vs a USB hole), mounting.


## Open items closed or gone quiet (moved 2026-12-17)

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

## Traps from the DevKit / old screen days (moved 2026-12-17)

- **A whole column reads "always pressed" (every key on it DOWN at boot) =
  its pull-up goes to GND, not 3V3.** (The setup before the MCP23017.) 2026-10-21: `EF0`–`EF3` on D34-VN, the
  breadboard's + rail was tied to GND; D34 read 0 V. Measure the pin against
  the DevKit's own GND pin, not a rail (a rail can be split or miswired).
- **Screen with CS on GND and RES on 3V3: backlight only, no picture**
  (2026-10-21, SPI mode 0, wiring checked by continuity). With CS on D15 and
  RES on D5, as on mukklet, it works. Untried: CS on GND with SPI mode 3
  (what CS-less ST7789 boards usually need). Not needed since the MCP23017
  freed the pins (2026-10-22).
- **Flashing failed once on each of the last 3 flashes, 2026-10-31** (`No serial data
  received`, `Serial data stream stopped`); each retry ended in `Done`. Cause unknown,
  the cable or USB connection not checked. Read the `Done`, it isn't a given here.
  2026-11-06 it failed twice in a row (`Serial data stream stopped`, then `The chip stopped responding`);
  `idf.py -p /dev/ttyUSB0 -b 115200 flash` worked first time. Later that day 2 of 6 flashes at 115200 failed too
  (`FAILED: CMakeFiles/flash.util`, once mid-write with the board still booting the new hash); a second
  `flash` ended in `Done` each time.
- esptool prints `Detected crystal freq 15.44 MHz ... Unsupported crystal`
  on this DevKit; flashing and boot work regardless.

## Decisions, full text (moved 2026-12-17)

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
  loose ("we can always edit"): `archive/enclosure/README.md` and `archive/enclosure/enclosure.scad`
  (MCP23017 at the toy, 4 wires to the box, the free ESP32 mini, amp left out).

## The toy's own screen taken off (2026-12-30)
The user removed the Waveshare 2" screen: the tablet shows everything. `USE_SCREEN 0` in `main/main.c`; the drawing code stays.
Closed with it, not solved:
- **Revisit: the screen flickers very little** (the user, 2026-12-24; seen on S3 boards 1 and 3, maybe older than them). Not on board 3 with a phone
  adapter, so likely the 3V3 dips (the backlight hangs on it). Ask first: does the whole screen dim, or do parts blink (= the redraw, firmware)?
  Then try ~220 uF across the screen's `VCC`/`GND`; for good: a low-dropout 3.3 V regulator for the screen alone. Neither tried.
