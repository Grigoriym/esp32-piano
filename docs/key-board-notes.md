# Key board and key/chord testing: traps

Moved out of CLAUDE.md on 2026-12-17 (read when the toy is open or a key or chord misbehaves). Some name the old
DevKit's port (`/dev/ttyUSB0`, CP2102); on the S3 it is `/dev/ttyACM0`, CH343, and the MCP23017 reads the lines.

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
  arecordmidi -p "Chicco Piano" -b 60 -t 1000 out.mid` (1 tick = 1 ms), then the drum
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
