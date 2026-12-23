#!/usr/bin/env python3
"""The real bridge (build-host/piano_bridge, or the one named) against a fake toy on a pty that is unplugged and
plugged in again: its clock and its message numbers start at 0, and every note must still play. On 2026-12-23 the
bridge took them for copies of the old ones: no sound until the count passed the old one. ~5 s, by hand, with the
piano service stopped (both would be "Chicco Piano"): test/bridge_replug.py [bridge]"""
import os
import pty
import struct
import subprocess
import sys
import threading
import time
import tty

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
if subprocess.run(["systemctl", "--user", "-q", "is-active", "chicco-piano"]).returncode == 0:
    sys.exit("stop the service first: systemctl --user stop chicco-piano")

BEFORE, AFTER = 300, 40
master, slave = pty.openpty()
tty.setraw(slave)
got = []


def play(notes, base, note):
    """Live notes as main/midi_link.c's serial_send makes them; base: when the toy got its power."""
    for seq in range(notes):
        us = int((time.monotonic() - base) * 1e6) & 0xFFFFFFFF
        pkt = struct.pack(">HIH", seq, us, 0) + bytes((0x90, note, 100))
        os.write(master, bytes([0xF5, len(pkt)]) + pkt + bytes([sum(pkt) & 255]))
        time.sleep(0.004)


bridge = subprocess.Popen(
    [sys.argv[1] if len(sys.argv) > 1 else "build-host/piano_bridge", "nohost.invalid", os.ttyname(slave)],
    stdout=subprocess.DEVNULL)
time.sleep(1.5)
dump = subprocess.Popen(["stdbuf", "-oL", "aseqdump", "-p", "Chicco Piano:0"], stdout=subprocess.PIPE, text=True)
threading.Thread(target=lambda: [got.append(line) for line in dump.stdout], daemon=True).start()
time.sleep(0.5)
try:
    play(BEFORE, time.monotonic() - 100, 60)
    play(AFTER, time.monotonic() - 1, 72)
    time.sleep(0.5)
finally:
    bridge.terminate()
    dump.terminate()
before = sum("Note on" in line and "note 60" in line for line in got)
after = sum("Note on" in line and "note 72" in line for line in got)
print(f"before the replug {before} of {BEFORE} notes, after it {after} of {AFTER}")
ok = before == BEFORE and after == AFTER
print("OK" if ok else "FAILED")
sys.exit(not ok)
