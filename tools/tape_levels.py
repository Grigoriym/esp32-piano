"""What the tape sounds like, in three numbers, and the page that shows them.

Used by tape_listen.py --page: http://127.0.0.1:21930/ (docs/tape-levels.html).
    loud    100 Hz - 8 kHz without the hum
    bright  2 - 8 kHz: falls when the head doesn't touch the tape firmly
    hum     50 Hz from the mains and its multiples up to 350 Hz
All in dB, 0 = as loud as the ADC can read.
"""
import cmath
import json
import math
import threading
import time
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

PORT = 21930
RATE = 32000
N = 4096  # 0.13 s, bins 7.8 Hz apart
PAGE = Path(__file__).resolve().parent.parent / "docs" / "tape-levels.html"
WINDOW = [0.5 - 0.5 * math.cos(2 * math.pi * i / N) for i in range(N)]
TURN = [cmath.exp(-2j * math.pi * i / N) for i in range(N // 2)]
NORM = 2 / (N * sum(w * w for w in WINDOW))
HUM = {k for f in range(50, 351, 50) for k in range(round(f * N / RATE) - 2, round(f * N / RATE) + 3)}


def fft(x, step=1):
    n = len(x)
    if n == 1:
        return x
    even, odd = fft(x[::2], step * 2), fft(x[1::2], step * 2)
    odd = [o * TURN[i * step] for i, o in enumerate(odd)]
    return [e + o for e, o in zip(even, odd)] + [e - o for e, o in zip(even, odd)]


def measure(samples):
    """N samples, full scale 1.0 -> the power of (loud, bright, hum)."""
    power = [abs(v) ** 2 * NORM for v in fft([s * w for s, w in zip(samples, WINDOW)])[: N // 2]]
    low, mid, high = (round(f * N / RATE) for f in (100, 2000, 8000))
    loud = sum(p for k, p in enumerate(power[low:high], low) if k not in HUM)
    return loud, sum(power[mid:high]), sum(power[k] for k in HUM)


def db(power):
    return round(10 * math.log10(max(power, 1e-12)), 1)


class Levels:
    def __init__(self):
        self.recent = deque(maxlen=N)
        self.heard = 0  # when the last samples came
        self.now = None  # smoothed over about a second
        self.history = deque(maxlen=120)  # a point a second

    def feed(self, samples):
        self.recent.extend(samples)
        self.heard = time.time()

    def run(self):
        second = 0
        while True:
            time.sleep(0.25)
            if time.time() - self.heard > 1:
                self.now = None
                self.recent.clear()
                continue
            samples = list(self.recent)
            if len(samples) < N:
                continue
            new = measure(samples)
            old = self.now or new
            self.now = [o + (n - o) * 0.25 for o, n in zip(old, new)]
            if time.time() - second >= 1:
                second = time.time()
                self.history.append([round(second), db(self.now[1])])
                print("loud {} bright {} hum {}".format(*map(db, self.now)), flush=True)

    def json(self):
        now = self.now
        names = ("loud", "bright", "hum")
        return json.dumps({"on": now is not None, "history": list(self.history),
                           **({n: db(p) for n, p in zip(names, now)} if now else {})}).encode()


def serve():
    """Starts the measuring and the page, gives back what to feed."""
    levels = Levels()

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_GET(self):
            if self.path == "/levels":
                body, kind = levels.json(), "application/json"
            elif self.path == "/":
                body, kind = PAGE.read_bytes(), "text/html; charset=utf-8"
            else:
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

    server = ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    threading.Thread(target=levels.run, daemon=True).start()
    print(f"levels: http://127.0.0.1:{PORT}/", flush=True)
    return levels
