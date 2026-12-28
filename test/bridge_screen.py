#!/usr/bin/env python3
"""The real bridge (build-host/piano_bridge, or the one named) against a fake toy on a pty: the toy's screen packets
(0xF6 frames, main/ui_wire.h) between notes and log lines must come out as datagrams on 127.0.0.1:21931, whole and in
order, every note must still play, scope.py's lines must come out there too as the Spectrum's part, and a "KNOB +1" on port 21930 must come down the cable. ~8 s, by hand, with the
piano service and the tablet's sender (piano-tablet) stopped: test/bridge_screen.py [bridge]"""
import ctypes
import os
import pty
import random
import socket
import struct
import subprocess
import sys
import threading
import time
import tty

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
if subprocess.run(["systemctl", "--user", "-q", "is-active", "chicco-piano"]).returncode == 0:
    sys.exit("stop the service first: systemctl --user stop chicco-piano")

ROUNDS = 300
random.seed(1)
master, slave = pty.openpty()
tty.setraw(slave)
base = time.monotonic() - 100
notes, down, screens = [], bytearray(), []
listen = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
listen.bind(("127.0.0.1", 21931))


def frame(start, pkt):
    return bytes([start, len(pkt)]) + pkt + bytes([sum(pkt) & 255])


def read_cable():
    while True:
        down.extend(os.read(master, 256))


def read_screens():
    while True:
        screens.append(listen.recv(2000))


bridge = subprocess.Popen(
    [sys.argv[1] if len(sys.argv) > 1 else "build-host/piano_bridge", "nohost.invalid", os.ttyname(slave)],
    stdout=subprocess.DEVNULL)
time.sleep(1.5)
dump = subprocess.Popen(["stdbuf", "-oL", "aseqdump", "-p", "Chicco Piano:0"], stdout=subprocess.PIPE, text=True)
threading.Thread(target=lambda: [notes.append(line) for line in dump.stdout], daemon=True).start()
threading.Thread(target=read_cable, daemon=True).start()
threading.Thread(target=read_screens, daemon=True).start()
time.sleep(0.5)
# The bridge says HELLO, and passes lines down the cable, only while a client called FLUID... reads its port.
alsa = ctypes.CDLL("libasound.so.2")
synth = ctypes.c_void_p()
assert alsa.snd_seq_open(ctypes.byref(synth), b"default", 2, 0) == 0  # 2: SND_SEQ_OPEN_INPUT
alsa.snd_seq_set_client_name(synth, b"FLUID fake")
port = alsa.snd_seq_create_simple_port(synth, b"in", 0x42, 1 << 20)  # WRITE | SUBS_WRITE, an application
addr = (ctypes.c_ubyte * 2)()
assert alsa.snd_seq_parse_address(synth, addr, b"Chicco Piano:0") == 0
assert alsa.snd_seq_connect_from(synth, port, addr[0], addr[1]) == 0
sent = []
KEEP = b"\x02keep"  # the toy still sends
os.write(master, frame(0xF6, KEEP))
time.sleep(0.1)
try:
    for seq in range(ROUNDS):
        # any bytes, the frames' own start bytes and line ends among them
        pkt = b"\x02" + bytes(random.choice((0xF5, 0xF6, 10, 9, random.randrange(256))) for _ in range(random.randint(1, 95)))
        sent.append(pkt)
        us = int((time.monotonic() - base) * 1e6) & 0xFFFFFFFF
        note = struct.pack(">HIH", seq, us, 0) + bytes((0x90, 60, 100))
        os.write(master, frame(0xF6, pkt) + b"KEY   a log li" + frame(0xF5, note) + b"ne\r\n")
        if seq % 10 == 0:
            listen.sendto(b"SCOPE " + bytes([48 + seq // 10]) * 32, ("127.0.0.1", 21930))
        time.sleep(0.005)
    bad = bytearray(frame(0xF6, b"\x01\x00broken"))
    bad[-1] ^= 1
    os.write(master, bytes(bad) + b"\r\n")
    end = time.monotonic() + 6
    quiet = time.monotonic() + 2.5  # longer than the spectrum stays live
    while time.monotonic() < quiet or (b"HELLO" not in down and time.monotonic() < end):
        os.write(master, frame(0xF6, KEEP))
        time.sleep(0.1)
    for line in (b"KNOB +1", b"KNOB press"):
        listen.sendto(line, ("127.0.0.1", 21930))
    time.sleep(0.5)
finally:
    bridge.terminate()
    dump.terminate()
played = sum("Note on" in line and "note 60" in line for line in notes)
parts = [p for p in screens if p[:2] == b"\x01\x0c"]  # version 1, part 12: live, frame (4 bytes), 32 levels
same = [p for p in screens if p[0] == 2 and p != KEEP] == sent
spectrum = {p[7:] for p in parts if p[2] == 1} == {bytes([i]) * 32 for i in range(ROUNDS // 10)}
dead = bool(parts) and parts[-1][2] == 0
print(f"spectrum: {'every picture' if spectrum else 'NOT every picture'}, then {'not live' if dead else 'still LIVE'}")
knob = b"KNOB +1\nKNOB press\n" in down
print(f"{ROUNDS} screen packets {'came the same' if same else 'did NOT come the same'}; "
      f"{played} of {ROUNDS} notes; the knob's lines {'came' if knob else 'did NOT come'}")
ok = same and spectrum and dead and played == ROUNDS and knob
print("OK" if ok else "FAILED")
sys.exit(not ok)
