#!/usr/bin/env python3
"""The toy's Scope screen (2026-12-17, the user's ask): the wave the PC plays, drawn on the toy.

Records what FluidSynth plays (the tone filter's sink, tools/tone.conf: only the piano's sound),
20 times a second takes a slice of it, starting at a rising zero crossing so the wave stands
still like on an oscilloscope, and sends it to the bridge on 127.0.0.1:SCOPE_PORT as
"SCOPE <N chars>": each char is a point, '0' + 0..63, 32 the middle line. The bridge passes the
line down the USB cable (tools/piano_bridge.c); main/ui.c draws it. Started by pc_synth.sh.
"""
import socket
import subprocess
import sys
import time

import numpy as np

RATE = 48000
POINTS = 292          # main/midi_link.h MIDI_LINK_SCOPE_N
WINDOW = 1200         # samples shown: 25 ms
FPS = 20
SCOPE_PORT = 21930    # tools/piano_bridge.c
FLOOR = 1500          # autoscale never zooms in past this peak: silence stays flat


def frame(samples, peak):
    """One slice: from the first rising zero crossing, WINDOW samples, as POINTS chars."""
    look = samples[: len(samples) - WINDOW]
    up = np.nonzero((look[:-1] < 0) & (look[1:] >= 0))[0]
    start = int(up[0]) + 1 if len(up) else 0
    w = samples[start:start + WINDOW].astype(np.float32)
    idx = np.linspace(0, WINDOW - 1, POINTS).astype(int)
    v = np.clip(np.round(32 + w[idx] / peak * 31), 0, 63).astype(np.uint8)
    return "SCOPE " + (v + ord("0")).tobytes().decode("ascii")


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    while True:
        rec = subprocess.Popen(["pw-record", "--target", "chicco_tone", "-P", "{ stream.capture.sink=true }",
                                "--rate", str(RATE), "--channels", "1", "--format", "s16", "-"],
                               stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        buf = np.zeros(0, dtype=np.int16)
        peak = float(FLOOR)
        next_t = time.monotonic()
        while True:
            chunk = rec.stdout.read(RATE * 2 // FPS)  # ~50 ms
            if not chunk:
                break
            buf = np.concatenate([buf, np.frombuffer(chunk[: len(chunk) // 2 * 2], dtype=np.int16)])[-RATE // 10:]
            now = time.monotonic()
            if now < next_t or len(buf) < 2 * WINDOW:
                continue
            next_t = now + 1 / FPS
            # Autoscale: up at once to a louder peak, down slowly; never below FLOOR.
            p = float(np.abs(buf).max())
            peak = max(FLOOR, p if p > peak else peak * 0.9 + p * 0.1)
            sock.sendto(frame(buf, peak).encode(), ("127.0.0.1", SCOPE_PORT))
        rec.wait()
        time.sleep(1)  # the filter's sink isn't there yet


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(0)
