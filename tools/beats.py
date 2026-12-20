#!/usr/bin/env python3
"""The user's list of beats (docs/beats.json) and the way to the toy, for docs/beats.html.

tools/live_server.py serves the page and calls this. A beat goes to the toy as a "BEAT ..." line
(main/beat_line.h) in a datagram to the bridge, which passes it down the cable; the toy answers in its
log (build-host/toy-serial.log, written by the bridge), which this follows:

    OWN   y|n <beat line>   what a style button has (y: the user's own); 8 = the draft, on no button
    KEEP  <beat line>       key 27: put it in the list; answered with "KEPT <what the toy's screen says>"

In the file a beat's drums are rows of steps: X loud, x soft, . nothing.
"""
import datetime
import json
import os
import socket
import subprocess
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIST = Path(os.environ.get("BEATS_LIST", ROOT / "docs/beats.json"))
LOG = Path(os.environ.get("BEATS_LOG", ROOT / "build-host/toy-serial.log"))
BRIDGE = ("127.0.0.1", int(os.environ.get("BEATS_BRIDGE", "21930")))  # tools/piano_bridge.c SCOPE_PORT
KIT_WAV = ROOT / "build-host/beat_kit.wav"
KIT_SLOT_S = 1.5  # each drum's place in it

# main/rhythm.c's orders.
BUTTONS = ["SLOW ROCK", "ROCK", "NEW AGE", "DISCO", "MARCH", "WALTZ", "SAMBA", "BLUES"]
TITLES = ["Techno", "Dubstep", "Breakbeat", "Eighties", "Industrial", "Broken toms", "Detroit", "Minimal"]
VELOCITY = [(110, 127), (110, 127), (110, 127), (105, 127), (105, 127), (110, 127), (105, 127), (95, 120)]
DRUMS = ["kick", "snare", "clap", "hat", "open", "tom", "tamb", "bell", "claves", "rumble"]
NOTES = [36, 38, 39, 42, 46, 48, 54, 56, 75, 35]
NAME_MAX = 15
DRAFT = len(BUTTONS)  # main/rhythm.h RHYTHM_DRAFT: the beat being made on the keys, on no button
BPM = (60, 200)
TOY_QUIET_S = 25  # the toy logs STATS every 10 s: quiet this long, it's off or unplugged


class BadBeat(ValueError):
    pass


def clean(b):
    """A beat from the page or the file, checked: what the toy's beat_line.c would refuse is refused here."""
    try:
        name = " ".join(str(b.get("name", "")).split())
        bpm, steps, frm = int(b["bpm"]), int(b["steps"]), int(b["from"])
        drums = {d: str(row) for d, row in b["drums"].items() if set(row) & set("xX")}
    except (KeyError, TypeError, ValueError, AttributeError) as e:
        raise BadBeat(f"not a beat: {e}") from e
    if len(name) > NAME_MAX or any(not " " <= c <= "~" for c in name):
        raise BadBeat(f"a name is up to {NAME_MAX} plain letters, digits and signs (the toy's screen shows it)")
    if not BPM[0] <= bpm <= BPM[1]:
        raise BadBeat(f"the tempo goes from {BPM[0]} to {BPM[1]} bpm")
    if steps not in (16, 32) or not 0 <= frm < len(BUTTONS):
        raise BadBeat("a beat is 16 or 32 steps")
    for d, row in drums.items():
        if d not in DRUMS or len(row) != steps or set(row) - set("xX."):
            raise BadBeat(f"bad row: {d} {row}")
    return {"name": name, "bpm": bpm, "steps": steps, "from": frm, "drums": {d: drums[d] for d in DRUMS if d in drums}}


def same(a, b):
    """The same beat, whatever its name."""
    return all(a[k] == b[k] for k in ("bpm", "steps", "from", "drums"))


def to_line(button, b):
    rest = f"{button} -"
    if b is not None:
        def bits(row, chars):
            return sum(1 << i for i, c in enumerate(row) if c in chars)
        rows = [b["drums"].get(d, "") for d in DRUMS]
        words = [bits(r, "xX") for r in rows] + [bits(r, "X") for r in rows]
        rest = f"{button} {b['bpm']} {b['steps']} {b['from']} " + "".join(f"{w:08x}" for w in words) + f" {b['name']}"
    return f"{sum(rest.encode()) & 0xff:02x} {rest}"


def from_line(line):
    """(button, beat), or None when garbled. The toy always sends the whole beat, never "-"."""
    try:
        if int(line[:2], 16) != sum(line[3:].encode()) & 0xff or line[2] != " ":
            return None
        button, bpm, steps, frm, words, name = line[3:].split(" ", 5)
        w = [int(words[i:i + 8], 16) for i in range(0, 8 * 2 * len(DRUMS), 8)]
        hits, loud = w[:len(DRUMS)], w[len(DRUMS):]
        drums = {d: "".join("X" if loud[i] >> s & 1 else "x" if hits[i] >> s & 1 else "." for s in range(int(steps)))
                 for i, d in enumerate(DRUMS)}
        button = int(button)
        if not 0 <= button <= DRAFT:
            return None
        return button, clean({"name": name, "bpm": bpm, "steps": steps, "from": frm, "drums": drums})
    except (ValueError, IndexError):
        return None


class Beats:
    def __init__(self):
        self.lock = threading.RLock()
        self.told = threading.Condition(self.lock)
        self.buttons = [None] * (DRAFT + 1)  # the draft last; each {"own": bool, "beat": beat}, as the toy told
        self.heard = 0.0
        self.talks = False  # it has told a beat since the bridge started: before, the bridge passes nothing down
        self.version = 1
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    # ---- the list ----
    def load(self):
        if not LIST.exists():
            return {"next": 1, "beats": []}
        return json.loads(LIST.read_text())

    def save(self, data):
        """Whole or not at all: never half a file."""
        fd, tmp = tempfile.mkstemp(dir=LIST.parent, prefix=".beats-")
        with os.fdopen(fd, "w") as f:
            json.dump(data, f, indent=2)
            f.write("\n")
        os.chmod(tmp, 0o644)
        os.replace(tmp, LIST)
        self.version += 1

    def add(self, beat, at=None):
        """Into the list (at: the place, else the end); a beat without a name gets "Beat N"."""
        beat = clean(beat)
        with self.lock:
            data = self.load()
            n = data["next"]
            data["next"] = n + 1
            entry = {"id": n, "made": datetime.date.today().isoformat(), **beat, "name": beat["name"] or f"Beat {n}"}
            data["beats"].insert(len(data["beats"]) if at is None else at, entry)
            self.save(data)
            return entry

    def change(self, ident, beat):
        beat = clean(beat)
        with self.lock:
            data = self.load()
            for e in data["beats"]:
                if e["id"] == ident:
                    e.update({**beat, "name": beat["name"] or e["name"]})
                    self.save(data)
                    return e
        raise BadBeat("that beat is no longer in the list")

    def delete(self, ident):
        with self.lock:
            data = self.load()
            data["beats"] = [e for e in data["beats"] if e["id"] != ident]
            self.save(data)

    def keep(self, beat):
        """Key 27. The toy's screen gets the answer."""
        with self.lock:
            there = next((e for e in self.load()["beats"] if same(e, beat)), None)
            if there:
                self.send(f"KEPT already {there['name']}"[:28])
                return
            try:
                entry = self.add({**beat, "name": ""})  # a changed beat isn't the one it was named for
            except OSError as e:
                print(f"beats: can't write {LIST}: {e}", flush=True)
                self.send("KEPT not saved: PC error")
                return
            self.send(f"KEPT saved: {entry['name']}")

    # ---- the toy ----
    def send(self, line):
        self.sock.sendto(line.encode(), BRIDGE)

    def put(self, button, beat):
        """Beat (None: the toy's own) on a style button. True once the toy says it has it."""
        if not 0 <= button <= DRAFT:
            raise BadBeat("no such button")
        if beat is not None:
            beat = clean(beat)

        def there():
            now = self.buttons[button]
            return now is not None and (not now["own"] if beat is None else same(now["beat"], beat))
        with self.told:
            if not self.connected():
                return False
            self.buttons[button] = None  # only an answer from now on counts
            for _ in range(3):  # a garbled line is dropped on either side: say it again
                self.send(f"BEAT {to_line(button, beat)}")
                if self.told.wait_for(there, timeout=1.0):
                    return True
            self.send("BEAT ?")
            return False

    def connected(self):
        return self.talks and time.monotonic() - self.heard < TOY_QUIET_S

    def line(self, line):
        """A line of the toy's log."""
        self.heard = time.monotonic()
        if line.startswith("OWN   ") and line[6:8] in ("y ", "n "):
            got = from_line(line[8:])
            if got:
                with self.told:
                    self.talks = True
                    now = {"own": line[6] == "y", "beat": got[1]}
                    if now != self.buttons[got[0]]:
                        self.buttons[got[0]] = now
                        self.version += 1
                    self.told.notify_all()
        elif line.startswith("KEEP  "):
            got = from_line(line[6:])
            if got:
                self.keep(got[1])

    def follow(self):
        """The toy's log as it grows. The bridge empties it at its start and when it's full."""
        try:
            pos = LOG.stat().st_size  # what's there is old: an old KEEP must not come back
        except FileNotFoundError:
            pos = 0
        rest = b""
        asked = 0.0
        while True:
            try:
                size = LOG.stat().st_size
                if size < pos:
                    pos, rest = 0, b""
                    self.talks = False
                    self.send("BEAT ?")  # only emptied for its size: the toy answers at once
                if size > pos:
                    with open(LOG, "rb") as f:
                        f.seek(pos)
                        got = f.read()
                    pos += len(got)
                    *lines, rest = (rest + got).split(b"\n")
                    for raw in lines:
                        self.line(raw.decode("ascii", "replace"))
            except FileNotFoundError:
                pos = 0
            if None in self.buttons and time.monotonic() - asked > 3:
                asked = time.monotonic()
                self.send("BEAT ?")
            time.sleep(0.1)

    def state(self):
        with self.lock:
            return {"version": self.version, "toy": self.connected(), "beats": self.load()["beats"],
                    "buttons": [{"name": n, "title": t, **(b or {"own": False, "beat": None})}
                                for n, t, b in zip(BUTTONS, TITLES, self.buttons)],
                    "draft": self.buttons[DRAFT] or {"own": False, "beat": None}, "drums": DRUMS, "velocity": VELOCITY, "slot": KIT_SLOT_S}


def kit_wav():
    """The toy's own drum sounds, one every KIT_SLOT_S at full velocity, for the page's Listen."""
    import render_riffs as rr
    if not KIT_WAV.exists() or KIT_WAV.stat().st_mtime < rr.KIT.stat().st_mtime:
        # One tick a 16th: at 60 bpm 1.5 s is 6 of them.
        step = round(KIT_SLOT_S * 4)
        # Each hit one tick into its slot: FluidSynth's player runs ~0.13 s ahead after a song's first event
        # (measured 2026-12-20), and the claves fell into the slot before. The page trims the silence.
        ev = [(0, 0, bytes([0xC9, 30])), (0, 0, bytes([0xB9, 7, 127]))]
        for i, note in enumerate(NOTES):
            ev += [(i * step + 1, 2, bytes([0x99, note, 127])), (i * step + step - 1, 1, bytes([0x89, note, 0]))]
        with tempfile.TemporaryDirectory(dir=KIT_WAV.parent) as d:
            mid, wav = Path(d, "kit.mid"), Path(d, "kit.wav")
            mid.write_bytes(rr.midi_file(60, step * len(NOTES), sorted(ev)))
            subprocess.run([str(rr.SYNTH), "-g", str(rr.LIVE_GAIN), "-F", str(wav), str(mid), rr.SF2, str(rr.KIT)],
                           check=True, capture_output=True)
            os.replace(wav, KIT_WAV)
    return KIT_WAV.read_bytes()
