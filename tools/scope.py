#!/usr/bin/env python3
"""The toy's Spectrum screen (2026-12-17, the user's ask; a wave first, "they look the same", then this):
bars from bass on the left to highs on the right, from what the PC plays.

Records what FluidSynth plays (the tone filter's sink, tools/tone.conf: only the piano's sound) and
20 times a second takes the last 4096 samples, splits them into BANDS log-spaced bands (40 Hz to
16 kHz), each band's level in dB (-60..0 dBFS) as 0..63, falling at most FALL a picture so the
bars drop smoothly. Sent to the bridge on 127.0.0.1:SCOPE_PORT as "SCOPE <BANDS chars>", each
'0' + 0..63; the bridge passes the line down the USB cable (tools/piano_bridge.c), main/ui.c draws
it. Started by pc_synth.sh with a Python that has numpy (the service's /usr/bin/python3 hasn't).
"""
import socket
import subprocess
import sys
import time

import numpy as np

RATE = 48000
BANDS = 32            # main/midi_link.h MIDI_LINK_SCOPE_N
N = 4096              # samples a picture: ~85 ms, 11.7 Hz a bin
FPS = 20
SCOPE_PORT = 21930    # tools/piano_bridge.c
LO, HI = 40.0, 16000.0
DB_FLOOR = -60.0      # a bar's bottom
FALL = 4              # levels a bar may drop a picture

EDGES = np.geomspace(LO, HI, BANDS + 1)
FREQS = np.fft.rfftfreq(N, 1 / RATE)
WINDOW = np.hanning(N).astype(np.float32)
# Each band's bins; the lowest bands are narrower than a bin: take at least the nearest one.
BINS = [np.nonzero((FREQS >= a) & (FREQS < b))[0] for a, b in zip(EDGES[:-1], EDGES[1:])]
BINS = [b if len(b) else np.array([int(np.argmin(np.abs(FREQS - (a + c) / 2)))])
        for b, a, c in zip(BINS, EDGES[:-1], EDGES[1:])]


def levels(samples):
    """Each band's level 0..63 from the last N samples (int16)."""
    x = samples[-N:].astype(np.float32) / 32768.0 * WINDOW
    mag = np.abs(np.fft.rfft(x)) * 4 / N  # a full-scale sine ~ 1
    out = []
    for b in BINS:
        db = 20 * np.log10(max(float(mag[b].max()), 1e-9))
        out.append(int(np.clip((db - DB_FLOOR) / -DB_FLOOR * 63, 0, 63)))
    return np.array(out)


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    while True:
        rec = subprocess.Popen(["pw-record", "--target", "chicco_tone", "-P", "{ stream.capture.sink=true }",
                                "--rate", str(RATE), "--channels", "1", "--format", "s16", "-"],
                               stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        buf = np.zeros(N, dtype=np.int16)
        shown = np.zeros(BANDS, dtype=int)
        next_t = time.monotonic()
        while True:
            chunk = rec.stdout.read(RATE * 2 // FPS // 2)  # ~25 ms
            if not chunk:
                break
            buf = np.concatenate([buf, np.frombuffer(chunk[: len(chunk) // 2 * 2], dtype=np.int16)])[-N:]
            now = time.monotonic()
            if now < next_t:
                continue
            next_t = now + 1 / FPS
            shown = np.maximum(levels(buf), shown - FALL)
            line = "SCOPE " + (shown.astype(np.uint8) + ord("0")).tobytes().decode("ascii")
            sock.sendto(line.encode(), ("127.0.0.1", SCOPE_PORT))
        rec.wait()
        time.sleep(1)  # the filter's sink isn't there yet


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(0)
