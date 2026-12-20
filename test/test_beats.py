#!/usr/bin/env python3
"""tools/beats.py without the toy: a fake one answers on the bridge's port and writes the log.

    python3 test/test_beats.py
"""
import os
import socket
import sys
import tempfile
import threading
import time
from pathlib import Path

tmp = tempfile.TemporaryDirectory()
toy = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
toy.bind(("127.0.0.1", 0))
os.environ.update(BEATS_LIST=f"{tmp.name}/beats.json", BEATS_LOG=f"{tmp.name}/toy.log",
                  BEATS_BRIDGE=str(toy.getsockname()[1]))
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import beats as B  # noqa: E402

BEAT = {"name": "My one", "bpm": 128, "steps": 16, "from": 0, "drums": {"kick": "X...X...X...X...", "bell": "..x............X"}}
TOYS = {"name": "", "bpm": 130, "steps": 16, "from": 0, "drums": {"kick": "X..............."}}
kept = []


def log(text):
    with open(os.environ["BEATS_LOG"], "a") as f:
        f.write(text + "\n")


def toy_run():
    drop = 1  # the first beat line is lost, as on a garbled cable
    while True:
        line = toy.recv(400).decode()
        if line == "BEAT ?":
            for b in range(9):
                log(f"OWN   n {B.to_line(b, TOYS)}")
        elif line.startswith("KEPT "):
            kept.append(line)
        elif drop:
            drop -= 1
        elif line.endswith(" -"):
            log(f"OWN   n {B.to_line(int(line[8]), TOYS)}")
        else:
            button, beat = B.from_line(line[5:])
            log(f"OWN   y {B.to_line(button, beat)}")


def wait(what):
    until = time.monotonic() + 5
    while not what():
        assert time.monotonic() < until, "timed out"
        time.sleep(0.02)


log(f"KEEP  {B.to_line(0, BEAT)}")  # from before the server's start: must not be added
threading.Thread(target=toy_run, daemon=True).start()
s = B.Beats()
threading.Thread(target=s.follow, daemon=True).start()
wait(lambda: None not in s.buttons)
assert s.load()["beats"] == []

# The line and back, and garbled.
line = B.to_line(6, BEAT)
assert B.from_line(line) == (6, BEAT)
assert B.from_line(line.replace("128", "129")) is None and B.from_line("") is None

# On a button (said twice: the first was lost), and the toy's own again.
assert s.put(4, BEAT) and s.buttons[4] == {"own": True, "beat": BEAT}
assert s.put(4, None) and not s.buttons[4]["own"]
assert s.put(B.DRAFT, BEAT) and s.state()["draft"]["own"] and len(s.state()["buttons"]) == 8

# Key 28, pressed twice: once in the list.
log(f"KEEP  {B.to_line(0, BEAT)}")
wait(lambda: len(kept) == 1)
log(f"KEEP  {B.to_line(3, BEAT)}")
wait(lambda: len(kept) == 2)
assert kept == ["KEPT saved: Beat 1", "KEPT already Beat 1"], kept
assert [e["name"] for e in s.load()["beats"]] == ["Beat 1"]

# Change, delete, and back at its place; numbers aren't used again.
s.change(1, {**BEAT, "bpm": 99})
two = s.add({**BEAT, "name": ""})
assert two["name"] == "Beat 2" and s.load()["beats"][0]["bpm"] == 99
first = s.load()["beats"][0]
s.delete(1)
s.add(first, at=0)
assert [e["name"] for e in s.load()["beats"]] == ["My one", "Beat 2"]

# What the toy would refuse.
for bad in ({"bpm": 20}, {"steps": 12}, {"name": "x" * 16}, {"name": "Бит"}, {"drums": {"kick": "X"}}, {"from": 8}):
    try:
        B.clean({**BEAT, **bad})
        raise SystemExit(f"accepted {bad}")
    except B.BadBeat:
        pass
# The log emptied under it (the bridge restarts).
open(os.environ["BEATS_LOG"], "w").close()
time.sleep(0.3)
log(f"OWN   y {B.to_line(2, BEAT)}")
wait(lambda: s.buttons[2]["own"])
print("beats: OK")
