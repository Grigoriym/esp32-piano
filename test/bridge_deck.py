#!/usr/bin/env python3
"""The real bridge (build-host/piano_bridge, or the one named) against a fake toy on a pty: a one-bar loop goes to deck A, the toy
goes silent, the deck must play on in time and stop when told (main/deck.h). ~8 s, by hand, with the piano
service stopped (both would be "Chicco Piano"): test/bridge_deck.py [bridge]"""
import os
import pty
import re
import struct
import subprocess
import sys
import threading
import time
import tty

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
if subprocess.run(["systemctl", "--user", "-q", "is-active", "chicco-piano"]).returncode == 0:
    sys.exit("stop the service first: systemctl --user stop chicco-piano")

BAR = 1000000
KEYS = (60, 62, 64, 65)
master, slave = pty.openpty()
tty.setraw(slave)
base = time.monotonic() - 100
got = []
seq = 0


def now():
    return int((time.monotonic() - base) * 1e6)


def send(at, *msg):
    """A frame as main/midi_link.c's serial_send makes it."""
    global seq
    n = now()
    pkt = struct.pack(">HIH", seq & 0xFFFF, n & 0xFFFFFFFF, max(0, at - n) // 100) + bytes(msg)
    seq += 1
    os.write(master, bytes([0xF5, len(pkt)]) + pkt + bytes([sum(pkt) & 255]))


def order(what, at, length, bar):
    """deck_line_write."""
    text = f"DECK  {what} 0 {at & 0xFFFFFFFF} {length} {bar}"
    total = 0
    for c in text:
        total = (total * 31 + ord(c)) & 255
    os.write(master, f"{text} {total:02x}\r\n".encode())


bridge = subprocess.Popen(
    [sys.argv[1] if len(sys.argv) > 1 else "build-host/piano_bridge", "nohost.invalid", os.ttyname(slave)],
    stdout=subprocess.DEVNULL)
time.sleep(1.5)
dump = subprocess.Popen(["stdbuf", "-oL", "aseqdump", "-p", "Chicco Piano:1"], stdout=subprocess.PIPE, text=True)
threading.Thread(target=lambda: [got.append((time.monotonic(), line)) for line in dump.stdout], daemon=True).start()
try:
    start = now() + 300000
    for i in range(4 * len(KEYS)):
        at = start + i * BAR // 4
        while now() < at - 150000:
            time.sleep(0.002)
        send(at, 0x99, 36, 100)
        send(at, 0x92, KEYS[i % 4], 80)
        send(at + 100000, 0x82, KEYS[i % 4], 0)
    hand_over = start + 4 * BAR
    order("L", hand_over, BAR, BAR)
    time.sleep(4.2)  # the toy says nothing
    order("S", hand_over + 5 * BAR, 0, 0)
    time.sleep(1.5)
finally:
    bridge.terminate()
    dump.terminate()

late = []
for t, line in got:
    m = re.search(r"Note on\s+2, note (\d+)", line)
    if m:
        due = base + (hand_over + len(late) * BAR // 4) / 1e6
        late.append((t - due) * 1000)
        assert int(m[1]) == KEYS[(len(late) - 1) % 4], "wrong note"
print(f"{len(late)} notes, {min(late, default=0):.2f} to {max(late, default=0):.2f} ms off")
ok = len(late) == 5 * len(KEYS) and max(map(abs, late)) < 5
print("OK" if ok else "FAIL: 20 notes within 5 ms expected")
sys.exit(not ok)
