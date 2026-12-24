#!/usr/bin/env python3
"""Plays the cassette deck's sound, coming from the tape ESP32 (tape-in/), on the PC.

    ~/.espressif/python_env/idf*_env/bin/python tools/tape_listen.py
        [--page] [--save x.wav] [--seconds N] [--quiet] [--gain 1.0] [--port /dev/ttyUSB0]

One line a second: the level, where the pin rests (about 2048 of 4095), the lowest and
highest reading (0 or 4095 = clipped), what got lost. --quiet doesn't play. Needs pyserial, aplay.
--page shows the levels on http://127.0.0.1:21930/ and waits for the board whenever it's
unplugged (tape_levels.py).
"""
import argparse
import array
import math
import queue
import struct
import subprocess
import sys
import threading
import time
import wave

import serial

import tape_levels

RATE = 32000  # what the board is asked for; the real one is measured
OVERSAMPLE = 6
SAMPLES = 256
MAGIC = b"TAPE"
HEAD = struct.Struct("<4sHHHH")
SIZE = HEAD.size + 2 * SAMPLES
SCALE = 32767 / (2048 * OVERSAMPLE)
BACKLOG = 60  # packets waiting to be played, 0.5 s: more is dropped


def packets(port, end):
    """Yields (seq, lost, low, high, samples), finding its place again after junk."""
    buf = b""
    last = time.time()
    while not end or time.time() < end:
        got = port.read(max(SIZE, port.in_waiting))
        if got:
            last = time.time()
        elif time.time() - last > 3:
            raise serial.SerialException("nothing from the board for 3 s")
        buf += got
        while True:
            at = buf.find(MAGIC)
            if at < 0:
                buf = buf[-3:]
                break
            buf = buf[at:]
            if len(buf) < SIZE + 4:
                break
            if buf[SIZE : SIZE + 4] != MAGIC:  # cut short, or the word inside the sound
                buf = buf[1:]
                continue
            _, seq, lost, low, high = HEAD.unpack_from(buf)
            yield seq, lost, low, high, array.array("H", buf[HEAD.size : SIZE])
            buf = buf[SIZE:]


class Player:
    """aplay in its own thread, so a full pipe never holds up the reading."""

    def __init__(self, rate):
        self.proc = subprocess.Popen(
            ["aplay", "-q", "-t", "raw", "-f", "S16_LE", "-c", "1", "-r", str(rate),
             "--buffer-time=200000", "-"], stdin=subprocess.PIPE)
        self.queue = queue.Queue(BACKLOG)
        self.dropped = 0
        threading.Thread(target=self.run, daemon=True).start()

    def run(self):
        try:
            while True:
                self.proc.stdin.write(self.queue.get())
                self.proc.stdin.flush()
        except BrokenPipeError:
            print("aplay stopped", flush=True)

    def play(self, data):
        try:
            self.queue.put_nowait(data)
        except queue.Full:
            self.dropped += 1


def arguments():
    args = argparse.ArgumentParser()
    args.add_argument("--page", action="store_true")
    args.add_argument("--save")
    args.add_argument("--seconds", type=float)
    args.add_argument("--quiet", action="store_true")
    args.add_argument("--gain", type=float, default=1.0)
    args.add_argument("--port", default="/dev/ttyUSB0")
    return args.parse_args()


def main():
    a = arguments()
    levels = tape_levels.serve() if a.page else None
    waiting = False
    while True:
        try:
            listen(a, levels)
            return
        except (serial.SerialException, OSError) as e:
            if not a.page:
                sys.exit(str(e))
            if not waiting:
                print(f"waiting for the board: {e}", flush=True)
            waiting = "could not open" in str(e)
            time.sleep(1)


def listen(a, levels):
    port = serial.Serial(baudrate=921600, timeout=0.05)
    port.port = a.port
    port.dtr = False
    port.rts = False
    port.open()

    saved = array.array("h")
    player = None
    rest = None  # where the pin rests, followed slowly and taken out
    start = shown = None
    count = missing = power = shown_count = 0
    low, high = 4095, 0
    expect = None
    try:
        for seq, lost, lo, hi, sums in packets(port, a.seconds and time.time() + a.seconds):
            now = time.time()
            if start is None:
                start = shown = now
            else:
                count += SAMPLES
                gap = (seq - expect) & 0xFFFF
                missing += gap
                count += gap * SAMPLES
            expect = (seq + 1) & 0xFFFF
            mean = sum(sums) / SAMPLES
            rest = mean if rest is None else rest
            out = array.array("h")
            for v in sums:
                rest += (v - rest) * 0.002  # ~10 Hz
                s = v - rest
                power += s * s
                out.append(max(-32768, min(32767, int(s * SCALE * a.gain))))
            shown_count += SAMPLES
            low, high = min(low, lo), max(high, hi)
            if a.save:
                saved.extend(out)
            if levels:
                levels.feed([v / 32768 for v in out])
            if player:
                player.play(out.tobytes())
            elif not a.quiet and now - start > 2:
                real = count / (now - start)
                player = Player(RATE if abs(real / RATE - 1) < 0.01 else round(real))
                for _ in range(12):  # 0.1 s ahead of the sound card
                    player.play(bytes(2 * SAMPLES))
            if now - shown >= 1:
                rms = math.sqrt(power / shown_count) / (2048 * OVERSAMPLE)
                print(f"level {20 * math.log10(max(rms, 1e-6)):6.1f} dB  rest {rest / OVERSAMPLE:4.0f}"
                      f"  low {low:4d} high {high:4d}  rate {count / (now - start):.0f}"
                      f"  lost {missing} cable, {lost} board, {player.dropped if player else 0} player",
                      flush=True)
                shown, power, shown_count, low, high = now, 0, 0, 4095, 0
    except KeyboardInterrupt:
        pass
    finally:
        port.close()
        if player:
            player.proc.kill()
        if a.save and count:
            real = count / max(time.time() - start, 0.001)
            with wave.open(a.save, "wb") as f:
                f.setnchannels(1)
                f.setsampwidth(2)
                f.setframerate(RATE if abs(real / RATE - 1) < 0.01 else round(real))
                f.writeframes(saved.tobytes())
            print(f"saved {a.save}, {len(saved) / real:.1f} s")


if __name__ == "__main__":
    main()
