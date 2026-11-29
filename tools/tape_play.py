#!/usr/bin/env python3
"""Plays sound files through the tape ESP32 (tape/) into the recorder's MIC.

    ~/.espressif/python_env/idf*_env/bin/python tools/tape_play.py a.mp3 b.mp3*3
        [--trim SECONDS] [--port /dev/ttyUSB0]

Files play back to back ("x.mp3*3" = three times); --trim cuts each to that length, so a
loop clip repeats on its bar line. Resets the board first. Needs ffmpeg and pyserial.
"""
import argparse
import subprocess
import sys
import time

import serial

RATE = 32000
CHUNK = 1024
AHEAD = 16  # chunks on the way: 16 KB of the board's 32 KB buffer


def decode(path, trim):
    cmd = ["ffmpeg", "-v", "error", "-i", path]
    if trim:
        cmd += ["-t", str(trim)]
    cmd += ["-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"]
    return subprocess.run(cmd, check=True, stdout=subprocess.PIPE).stdout


def wait_ready(port):
    port.reset_input_buffer()
    port.dtr = False
    port.rts = True
    time.sleep(0.1)
    port.rts = False
    seen = b""
    end = time.time() + 5
    while b"READY" not in seen:
        if time.time() > end:
            sys.exit("the board did not say READY")
        seen += port.read(256)


def main():
    args = argparse.ArgumentParser()
    args.add_argument("files", nargs="+")
    args.add_argument("--trim", type=float)
    args.add_argument("--port", default="/dev/ttyUSB0")
    a = args.parse_args()

    pcm = b""
    for spec in a.files:
        path, _, times = spec.partition("*")
        pcm += decode(path, a.trim) * int(times or 1)
    pcm += bytes(RATE)  # half a second of silence
    pcm += bytes(-len(pcm) % CHUNK)
    chunks = len(pcm) // CHUNK
    print(f"{len(pcm) / 2 / RATE:.1f} s of sound", flush=True)

    port = serial.Serial(baudrate=921600, timeout=0.05)
    port.port = a.port
    port.dtr = False
    port.rts = False
    port.open()
    wait_ready(port)
    port.read(64)  # the rest of the READY line
    print("playing", flush=True)
    sent = played = 0
    start = last = time.time()
    while played < chunks:
        while sent < chunks and sent - played < AHEAD:
            port.write(pcm[sent * CHUNK : (sent + 1) * CHUNK])
            sent += 1
        n = port.read(max(1, port.in_waiting)).count(b"+")
        played += n
        if n:
            last = time.time()
        elif time.time() - last > 3:
            sys.exit(f"the board stopped after {played} of {chunks} chunks")
    print(f"done in {time.time() - start:.1f} s")


if __name__ == "__main__":
    main()
