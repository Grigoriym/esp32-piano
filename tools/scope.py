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

from array import array

RATE = 48000
POINTS = 292          # main/midi_link.h MIDI_LINK_SCOPE_N
WINDOW = 1200         # samples shown: 25 ms
FPS = 20
SCOPE_PORT = 21930    # tools/piano_bridge.c
FLOOR = 1500          # autoscale never zooms in past this peak: silence stays flat


def frame(samples, peak):
    """One slice: from the first rising zero crossing, WINDOW samples, as POINTS chars.
    Plain Python: the service's python3 (/usr/bin) has no numpy."""
    start = 0
    for i in range(len(samples) - WINDOW - 1):
        if samples[i] < 0 <= samples[i + 1]:
            start = i + 1
            break
    out = []
    for k in range(POINTS):
        x = samples[start + k * (WINDOW - 1) // (POINTS - 1)]
        out.append(chr(ord("0") + min(63, max(0, round(32 + x / peak * 31)))))
    return "SCOPE " + "".join(out)


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    while True:
        rec = subprocess.Popen(["pw-record", "--target", "chicco_tone", "-P", "{ stream.capture.sink=true }",
                                "--rate", str(RATE), "--channels", "1", "--format", "s16", "-"],
                               stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        buf = array("h")
        peak = float(FLOOR)
        next_t = time.monotonic()
        while True:
            chunk = rec.stdout.read(RATE * 2 // FPS)  # ~50 ms
            if not chunk:
                break
            more = array("h")
            more.frombytes(chunk[: len(chunk) // 2 * 2])
            buf = (buf + more)[-RATE // 10:]
            now = time.monotonic()
            if now < next_t or len(buf) < 2 * WINDOW:
                continue
            next_t = now + 1 / FPS
            # Autoscale: up at once to a louder peak, down slowly; never below FLOOR.
            p = float(max(max(buf), -min(buf)))
            peak = max(FLOOR, p if p > peak else peak * 0.9 + p * 0.1)
            sock.sendto(frame(buf, peak).encode(), ("127.0.0.1", SCOPE_PORT))
        rec.wait()
        time.sleep(1)  # the filter's sink isn't there yet


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(0)
