#!/usr/bin/env python3
"""Serves docs/live.html and streams what the "Chicco Piano" port plays to it.

    python3 tools/live_server.py          then open http://127.0.0.1:21929/

The PC side of the toy (tools/pc_synth.sh) starts it too. It runs `aseqdump` on
the bridge's ALSA port, so the page sees what FluidSynth gets, at the time it
gets it (the beat and the loop come from the bridge already on time). Each
message goes to the page as a Server-Sent Event: JSON with t (seconds, this
server's clock), type (on/off/cc/prog/bend), ch (1-16) and the values. When
the bridge isn't running, it retries every 2 s; the page shows "waiting".

http://127.0.0.1:21929/beats is the user's list of beats (docs/beats.html, tools/beats.py).
"""
import json
import os
import queue
import re
import subprocess
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import beats as beats_mod

PORT = int(os.environ.get("LIVE_PORT", "21929"))
DOCS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs")
SOURCE = "Chicco Piano"

beats = beats_mod.Beats()
clients = set()
clients_lock = threading.Lock()
state = {"source": False, "programs": {}}  # programs: the last one per channel, for a page opened later

LINE = re.compile(r"^\s*\d+:\d+\s+(Note on|Note off|Control change|Program change|Pitch bend)\s+(\d+),\s*(.*)$")


def broadcast(ev):
    data = json.dumps(ev)
    with clients_lock:
        for q in list(clients):
            try:
                q.put_nowait(data)
            except queue.Full:
                pass  # a stuck page loses events, never the reader


def parse(line):
    m = LINE.match(line)
    if not m:
        return None
    kind, ch, rest = m.group(1), int(m.group(2)) + 1, m.group(3)
    vals = dict((k, int(v)) for k, v in re.findall(r"(\w+) (-?\d+)", rest))
    t = time.monotonic()
    if kind == "Note on" and vals.get("velocity", 0) > 0:
        return {"t": t, "type": "on", "ch": ch, "note": vals["note"], "vel": vals["velocity"]}
    if kind in ("Note on", "Note off"):
        return {"t": t, "type": "off", "ch": ch, "note": vals["note"]}
    if kind == "Control change":
        return {"t": t, "type": "cc", "ch": ch, "cc": vals["controller"], "value": vals["value"]}
    if kind == "Program change":
        return {"t": t, "type": "prog", "ch": ch, "program": vals["program"]}
    return {"t": t, "type": "bend", "ch": ch, "value": vals["value"]}


def reader():
    while True:
        try:
            p = subprocess.Popen(["aseqdump", "-p", SOURCE], stdout=subprocess.PIPE,
                                 stderr=subprocess.DEVNULL, text=True, bufsize=1)
        except FileNotFoundError:
            sys.exit("aseqdump not found (alsa-utils)")
        first = True
        for line in p.stdout:
            if first:
                first = False
                state["source"] = True
                broadcast({"t": time.monotonic(), "type": "source", "up": True})
            ev = parse(line)
            if ev:
                if ev["type"] == "prog":
                    state["programs"][ev["ch"]] = ev["program"]
                broadcast(ev)
        p.wait()
        if state["source"]:
            state["source"] = False
            broadcast({"t": time.monotonic(), "type": "source", "up": False})
        time.sleep(2)


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        if self.path == "/events":
            self.events()
        elif self.path in ("/", "/live.html"):
            self.page("live.html")
        elif self.path in ("/beats", "/beats.html"):
            self.page("beats.html")
        elif self.path == "/api/beats":
            self.answer(200, json.dumps(beats.state()).encode(), "application/json")
        elif self.path == "/api/kit.wav":
            try:
                self.answer(200, beats_mod.kit_wav(), "audio/wav")
            except (OSError, subprocess.CalledProcessError) as e:
                self.answer(500, str(e).encode(), "text/plain")
        else:
            self.send_error(404)

    def page(self, name):
        with open(os.path.join(DOCS, name), "rb") as f:
            self.answer(200, f.read(), "text/html; charset=utf-8")

    def answer(self, code, body, kind):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        """The beats page's buttons: {"do": add|change|delete|put, ...}. Only from the page itself: another
        site open in the browser can't send JSON here without the browser asking first, which isn't answered."""
        if self.path != "/api/beats" or self.headers.get("Content-Type") != "application/json":
            self.send_error(404)
            return
        try:
            q = json.loads(self.rfile.read(min(int(self.headers.get("Content-Length", 0)), 65536)))
            out = {"ok": True}
            if q["do"] == "add":
                out["beat"] = beats.add(q["beat"], q.get("at"))
            elif q["do"] == "change":
                out["beat"] = beats.change(q["id"], q["beat"])
            elif q["do"] == "delete":
                beats.delete(q["id"])
            elif q["do"] == "put":
                if not beats.put(q["button"], q["beat"]):
                    out = {"ok": False, "error": "The toy didn't answer. Is it on, with its cable in?"}
            else:
                out = {"ok": False, "error": "unknown request"}
        except beats_mod.BadBeat as e:
            out = {"ok": False, "error": str(e)}
        except (KeyError, TypeError, ValueError) as e:
            out = {"ok": False, "error": f"bad request: {e}"}
        except OSError as e:
            out = {"ok": False, "error": f"can't write the list: {e}"}
        self.answer(200, json.dumps({**out, "state": beats.state()}).encode(), "application/json")

    def events(self):
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        q = queue.Queue(maxsize=2000)
        with clients_lock:
            clients.add(q)
        try:
            hello = {"t": time.monotonic(), "type": "source", "up": state["source"], "now": time.monotonic(),
                     "programs": state["programs"]}
            self.wfile.write(f"data: {json.dumps(hello)}\n\n".encode())
            self.wfile.flush()
            while True:
                try:
                    data = q.get(timeout=10)
                    self.wfile.write(f"data: {data}\n\n".encode())
                except queue.Empty:
                    self.wfile.write(b": ping\n\n")  # notices a closed page
                self.wfile.flush()
        except (BrokenPipeError, ConnectionResetError):
            pass
        finally:
            with clients_lock:
                clients.discard(q)


if __name__ == "__main__":
    threading.Thread(target=reader, daemon=True).start()
    threading.Thread(target=beats.follow, daemon=True).start()
    server = ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    server.daemon_threads = True
    print(f"live: http://127.0.0.1:{PORT}/", flush=True)
    server.serve_forever()
