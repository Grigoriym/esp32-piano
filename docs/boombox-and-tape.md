# Boom box and tape recorders: full notes

Moved out of CLAUDE.md on 2026-12-17. The boom box knob base and plate (2026-12-03 to 12-06), the Tokyo Flipper boom box teardown, the SL 53 and Nordmende recorders, the tape ESP (`tape/`).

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
- The cardboard/paper template: `archive/docs/boombox-panel.pdf` is enlarged 1/0.96 for a print with "Shrink to Printable Area".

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
(**with the beige wheel inside the loop its left spindle turns the wrong way; the path to use is at the end, 2026-12-23**) crossed it turned the capstan backwards (a paper strip between capstan and roller went right; it must go left). The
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
- **Song #11 recorded for a reel (2026-12-25, the user: "recorded"; how it sounds on playback not said):** same wiring, now on the
  ELEGOO `70:4b:ca:4d:f0:1c` (it has the `tape/` firmware, no longer the toy's). `tape_play.py
  'docs/riffs-audio/17-song-11-all.mp3*40' --trim 14.769` (8 bars at 130 bpm: the mp3 is 0.04 s longer). At the recorder's
  level the song can't be made out in headphones: for a wiring check, `GAIN` 65536 / 10 in a copy, recorder unplugged, then
  the normal one back. `the board stopped after 36946 of 36954 chunks` at the very end = all of it played.
- Not looked at: the PCM5102 wires `L`/`G` the user soldered (not needed now). A cassette's leader (first ~5-10 s)
  takes no recording. The small jack beside `MIC` is likely REMOTE (usual layout, not checked).
- The 30 min beat stopped after 13 min with `the board stopped after ...`: the user had unplugged the board. Up to then
  no fault seen; a whole tape side (30+ min) hasn't been run. The PC names `the board stopped`, not the unplugging.
- Order that worked for a new DAC: a loud tone into headphones (`LOUD_TEST 1` in the tone test, recorder unplugged) before the
  recorder. The first tape pass was made with the PCM5102's GND/VIN not wired (noise only, no error).
- Next (not said by the user): the SL 53 (needs a belt), the boom box strip. Offered: any file the user names.
- `pkill -f tape_play.py` from a command that contains that text kills its own shell: use TaskStop or `pgrep -f 'tape_pla[y]'`.


**TA7668 preamp, first power (2026-12-22):** tested alone on the PeakTech, 15 V. Order of the plan: preamp alone with
headphones, then a separate ESP32 (not the piano's S3) listening to it, the motor's MOSFET later.
- Middle pin of `IN` and of `OUT` = ground (0 Ohm to the middle leg of the regulator, a `TA7808S`, 8 V).
- **The board stays dead (0 A) until the two `K` pins of the 4-pin `DJ` connector are joined**: the supply goes through
  them on its way to the rectifier (likely meant for the deck's switch; `DJ` likely = motor, its other 2 pins not measured).
- With `K`-`K` joined: a short jump at switch-on (~0.05 A), then a steady 0.011 A; 8.03 V after the regulator.
- The blue supply terminal was replaced by the user (one screw of the original didn't clamp).
- `OUT`'s outer pins: 1.2 V right after switch-on, falling steadily (output capacitors draining into the meter).
- Photos: `docs/teardown/boombox/2026-12-22-*`.
**The deck's heads (2026-12-22, the photos):** the metal head in the middle has red + white and the cable's shield on the
frame: it plays. The cream plastic head beside it has the thin red + brown pair: likely the erase head, leave it off.
The user desoldered the old wires (the photos show where they were); the motor's wire is unchanged.
**Next (the user: tomorrow):** PSU off; playing head: one pin -> either outer pin of `IN`, the other pin **and** the
metal frame -> `IN`'s middle pin (which head pin is which doesn't matter; ~2 s per joint, short wires or the old shielded
cable). `K`-`K` stays joined. Then headphones on `OUT` (asked, not answered: a 3.5 mm socket or an old audio cable?),
then a tape with the motor on its own supply (white `+`, 5-6 V), then the ESP32.
**Head wired (2026-12-23, the user's photo `2026-12-23-head-new-wires.jpg`):** new wires on the playing head: white = the pin nearer the
cream head, green = the other pin, black = the frame. On `IN`: white -> `R`, green + black -> `GND`. `IN` and `OUT` are both
printed L / GND / R on the board. Listening goes through the Freenove module's `L G R G` pins and the kit speaker on `R+`/`R-`
(its jack not used: how it's wired inside isn't known). **Powered the same day:** the module from an ESP32's 3V3 on a phone
charger = quiet hiss; the preamp's 15 V on = a bit louder hiss; touching white's joint on the head = buzz, so head wire -> preamp ->
module -> speaker works. The PeakTech has one output, so the motor runs from the ESP32's `VIN`. Every wire: `docs/tape-wiring.html`.

**The tape spills in PLAY (2026-12-23; a new belt path seems to help, see the end of this list, the user is watching it).** Everything here is seen from the front with the deck's buttons at
the top. The sound path is done and heard (above), no tape has been heard through it yet.
- Motor on the ESP32's `VIN` = 4.7 V: turns. The left spindle (it winds the tape up in PLAY) didn't; the same at 6.0 V from the
  PeakTech, so not the voltage. With a cassette the right reel turned (the tape pulls it) and the tape spilled.
- The user found why it stood still: the belt passes the **big beige wheel** (it drives the left spindle) without gripping it; the
  belt pushed closer by hand picks the wheel up. The user fixed that (how: not said; suggested was a small belt in its groove). Then both reels
  turned with a cassette, the tape spilled only sometimes.
- **The left spindle's top edge moves right in PLAY, no cassette (the user). It must move left** (both reels of a cassette turn the same
  way, against the clock hands): so it pushes tape out. This is the finding to start from.
- Tried last: the belt's motor-to-flywheel side (right side seen from the back, buttons up) moved to the other side of the beige wheel, to
  reverse it. A path **worked out from the turning directions, never seen on this deck**. "It didn't help" (the user); what it did isn't
  known, nor whether the belt was put back or the addition taken off.
- Not known: the original belt path. The note of 2026-11-28 (uncrossed = the capstan right) didn't check the left spindle's direction.
- Isopropyl alone isn't wanted ("not a permanent
  solution"). Other way out: another deck (the Nordmende plays tapes) into the preamp or the PC's line-in.
- The motor was last on the PeakTech (6.0 V, 0.5 A), so the preamp has no 15 V: one output. For sound the motor goes back on `VIN`, as on
  `docs/tape-wiring.html`.
- **The belt path to use (2026-12-23): `docs/teardown/boombox/2026-12-23-belt-path.jpg`.** Seen from the back, buttons up: uncrossed, **both**
  sides of the belt pass to the **right** of the big beige wheel; the left side lies in its groove, the right side doesn't touch it. So the
  wheel is outside the loop and turns against the motor, the flywheel with it. Worked out from the photos and the motor's measured
  direction (clockwise from the back). The wheel's spring seems to press it to the spindle (photo read), and a belt on its right pushes
  the same way. The user: "seems to helped, though I will observe". Not said: the spindle's direction now, or whether a cassette was in.
- **First tape heard through the new electronics (2026-12-23, the user):** head -> TA7668 (PeakTech 15 V) -> Freenove -> speaker, the motor on
  the ESP32's `VIN`: "I heard the sound, though not clear". The sound gets tuned once the setup is finished (the user's call).
- **Plan, USB only (no PSU):** 5 V from the ESP32's `VIN` -> boost board 1 (6.0 V) -> motor; -> boost board 2 (15 V) -> preamp (the listing asks
  for DC 12-22 V). Both from the 10-pack, never powered yet. Not known: whether they add a whine; the total current (estimate ~0.5 A).
- **Boost boards (2026-12-24, the user's readings):** board 1 set to 6.0 V from 4.7 V, 5.9 V with the motor running from the ESP32's `VIN`.
  One board went into the PeakTech's current limit (0.3 A) while its screw was turned with no load, set aside as bad (cause not known).
  Board 2 set to 15 V for the preamp, not connected yet.
- **A loud "eeee" with board 2 on the preamp (2026-12-24, the user):** louder than the tape, no tape needed. The same with the motor's board off;
  "quieter for sure" with the PeakTech instead of board 2 (a rest stays, source not known). Being tried: 100 Ohm + 330 uF / 25 V
  between board 2 and the preamp (drawn in `docs/tape-wiring.html`): **not tested yet** (a first "it is gone" was with
  board 2 not connected to `VIN`, so the preamp had no power). Built on
  a small breadboard: `VOUT-` straight to the preamp, `VOUT+` through the resistor, the capacitor across the preamp's side.
- **The whine's way in (2026-12-24, the user's ears):** with the filter in and board 2 on the ESP32's `VIN` it was still loud; the same board on the
  PeakTech (4.7 V, own supply, filter kept) "quieter for sure". So the 5 V and ground shared with the ESP32 and the amp carry most of it.
  A second USB cable for the deck would do it, but the user doesn't want two cables (fine for an MVP). **Ordered: an isolated converter,
  B0515S-1W** (5 V -> 15 V, 67 mA), to replace board 2; the filter stays. Measure its output before connecting it (unregulated, the
  preamp takes up to 22 V). Not tested: whether the motor's board, on the same 5 V, adds noise too. Until it arrives: the PeakTech.
- **The tape into the PC (2026-12-24, started):** `tape-in/` = the deck's ESP32 firmware (D34, 192 kHz readings summed by 6 to 32 kHz,
  921600 baud), `tools/tape_listen.py` (IDF python env) plays it and saves a WAV. Flashed on a diymore DevKit (CH340, MAC
  `b4:bf:e9:62:2b:e8`): 32000 samples/s, nothing lost in 12 s, D34 not wired yet (reads 0). The Freenove module and the speaker come off.
  Between the preamp and D34, on a mini breadboard: 1 uF, two 10k, 1k (`docs/tape-wiring.html`).
- **Wired the same day, the user hears the tape through the PC, "as if underwater".** The pin rests at ~1770 of 4095 with the preamp off.
  Recorded: the music is gone above ~1.5 kHz while the hiss goes on evenly to 13 kHz, so the treble is likely lost at the head or tape
  (angle, dirt, contact; not checked), not on the way to the PC. With no tape running: a 50 Hz hum at -23 dB (150 and 250 Hz ~13 dB lower);
  the music is louder. No clipping (readings 592-2994).
- It plays by itself while the ESP32 is plugged in: `tape-listen`, a transient user unit made with `systemd-run` (`Restart=always`, gone after a PC restart,
  log `journalctl --user -u tape-listen`). It holds the port: stop it before a flash.
  Record what plays: `pw-record --target alsa_playback.aplay`.
- **Why it sounds underwater (2026-12-24, found): PLAY rests too early, so the head doesn't touch the tape firmly.** The head moves with the PLAY button
  and slides back when the user lets go (the user, cassette out). Recorded with PLAY held down hard against PLAY resting: 1-2 kHz +11 dB, 2-4 kHz +15 dB,
  4-8 kHz +12 dB (parts of the tape differ, so rough). Not the new head wires (the user). To do: make PLAY rest deeper, at its catch; not looked at yet.
- **The catch (2026-12-24, the user's two photos, `2026-12-24-play-catch-*.jpg`):** PLAY's pin hooks under a tooth of the sliding bar. In one the pin touches the
  tooth, in the other (pressed harder) a gap opens, ~0.5 mm (estimate from the photo, not measured). Being tried: a thin strip in that gap, card first.
- **The sound's levels on a page (2026-12-24):** http://127.0.0.1:21930/ while `tape-listen` runs (`tape_listen.py --page`, `tools/tape_levels.py`,
  `docs/tape-levels.html`). "Bright sound" (2-8 kHz) is the one for the head: about -47 dB with PLAY resting, -32 dB held down, -49.5 dB = only hiss.
  It waits for the ESP32 when unplugged. Start and stop: `tools/tape.sh`, `tools/tape.sh stop`.
- **Starts and stops with the piano service since 2026-12-29** (the user's ask): `tools/tape-listen.service`, hooked to `chicco-piano.service`,
  replaces the transient unit. `tools/tape.sh` still does the tape alone. No PeakTech any more: the ESP32 powers it all (the user).
- PLAY's pin can't take a heat-shrink tube (the spring wire is in the way, the user). Idea now: a 0.3-0.4 mm piece superglued under the tooth. Not tried.
- Several cassettes sound the same (the user, 2026-12-24), so it's the deck; the levels page follows a finger on PLAY. The user's idea: a printed adapter at the head's two screws
  (`2026-12-24-head-screws.jpg`). Against it: 0.5 mm forward would make the new screw holes overlap the old, and a plate under the ears lifts the head off its track;
  the left screw is under old lacquer (already there with the old wires, `2026-12-22-heads-old-wires.jpg`), likely the factory's seal on the head's angle: leave it.
  Offered instead: a printed cap over the tooth.
- **Decided (the user, 2026-12-24): PLAY and the head stay as they are**, no cap, glue or adapter: some songs already reach the page's "clear" mark. Why PLAY rests early isn't known.
- **Names (the user, 2026-12-24):** tape booster = boost board 1 (6 V, the motor), preamp booster = board 2 (15 V, the preamp).
- **The hum (2026-12-24):** -25 dB with no tape in the first recording (PeakTech on the preamp booster). Moving the PeakTech away: no change; the preamp's `IN` `R` shorted to `GND`: the
  Hum bar stayed, a quiet sound went away (the user). Later the same evening, still on the PeakTech, the whole sound without a tape was -36.6 dB, so the hum was already lower: why isn't known.
  With both boosters on the ESP32's `VIN` and no PeakTech: hum -45 dB, a faint whine at ~800 Hz. The log has the three levels each second since then.

  | No tape playing, the page's values | Hum | Loudness | Bright |
  |---|---|---|---|
  | 2026-12-24, ESP32's USB only (both boosters on its `VIN`) | -44 dB | -36 dB | -44 dB |
  | the same with the PeakTech on the preamp booster (4.7 V, 0.3 A) | -47 dB | -48 dB | -51 dB |

  So the PeakTech doesn't make the hum; on the ESP32's 5 V the rest (whine, hiss) is 12 dB louder: the B0515S-1W's job. What made the afternoon's -25 dB hum isn't known.
