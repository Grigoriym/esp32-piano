#!/usr/bin/env python3
"""The boom box's TONE slider as a DJ filter on the PC (2026-12-17, started by tools/pc_synth.sh).

The toy sends the slider as CC 117 on channel 16 (main.c send_tone): 0 = the treble end, 64 the
middle, 127 = the bass end. tools/tone.conf (a PipeWire filter-chain, sink "chicco_tone") has a
low-pass then a high-pass. Middle: both open (flat). Toward bass the low-pass closes (muffled),
toward treble the high-pass opens (thin). This script:
- keeps FluidSynth's output linked into chicco_tone (checked each second: a restarted synth or
  WirePlumber links it straight to the speakers again),
- reads the toy's messages with aseqdump and sets the two frequencies with pw-cli.
"""
import json
import re
import subprocess
import sys
import threading
import time

SOURCE = "Chicco Piano"
TONE_CC = 117
FLAT = 6          # +-6 around the middle is flat
LP_MIN = 150.0    # Hz, the low-pass at the bass end
HP_MAX = 2500.0   # Hz, the high-pass at the treble end
OPEN_LP, OPEN_HP = 20000.0, 10.0


def run(*args):
    return subprocess.run(args, capture_output=True, text=True, timeout=5).stdout


def nodes():
    """node.name -> id, and FluidSynth's output node id. pw-dump's output can come cut off while
    the graph changes (2026-12-17: a JSON error killed this script mid-slide, the filter stayed
    muffled): then nothing, and the caller tries again."""
    names, fluid = {}, None
    try:
        dump = json.loads(run("pw-dump") or "[]")
    except ValueError:
        return names, fluid
    for o in dump:
        p = o.get("info", {}).get("props", {}) if isinstance(o.get("info"), dict) else {}
        name = p.get("node.name")
        if name:
            names[name] = o["id"]
        if p.get("media.class") == "Stream/Output/Audio" and name == "FluidSynth":
            fluid = o["id"]
    return names, fluid


def freqs(v):
    """Slider level -> (low-pass, high-pass) in Hz."""
    mid = 64
    if v > mid + FLAT:  # bass side: the low-pass closes
        t = (v - mid - FLAT) / (127 - mid - FLAT)
        return OPEN_LP * (LP_MIN / OPEN_LP) ** t, OPEN_HP
    if v < mid - FLAT:  # treble side: the high-pass opens
        t = (mid - FLAT - v) / (mid - FLAT)
        return OPEN_LP, 30.0 * (HP_MAX / 30.0) ** t
    return OPEN_LP, OPEN_HP


last = None  # the slider's last level, set again when the filter restarts


def keep_linked():
    """FluidSynth -> chicco_tone, not straight to a sink."""
    global tone_node
    seen = None
    while True:
        try:
            node = nodes()[0].get("chicco_tone")
            if node is not None and node != seen:
                tone_node = node
                if last is not None:
                    set_tone(last)
            if node is not None:
                seen = node
            links = run("pw-link", "-l")
            if "FluidSynth:output_FL" in run("pw-link", "-o"):
                tone_up = "chicco_tone:playback_FL" in run("pw-link", "-i")
                # No filter (it died): straight to the default sink, never silent.
                sink = "chicco_tone" if tone_up else run("pactl", "get-default-sink").strip()
                for c in ("FL", "FR"):
                    out = f"FluidSynth:output_{c}"
                    block = re.search(rf"^{re.escape(out)}\n((?:  \|-> .*\n)*)", links, re.M)
                    targets = re.findall(r"\|-> (\S+)", block.group(1)) if block else []
                    if tone_up and f"chicco_tone:playback_{c}" not in targets:
                        run("pw-link", out, f"chicco_tone:playback_{c}")
                        print(f"{time.strftime('%T')} FluidSynth {c} -> chicco_tone", flush=True)
                    elif not tone_up and not targets and sink:
                        run("pw-link", out, f"{sink}:playback_{c}")
                        print(f"{time.strftime('%T')} no tone filter: FluidSynth {c} -> {sink}", flush=True)
                    for t in targets if tone_up else []:
                        if not t.startswith("chicco_tone:"):
                            run("pw-link", "-d", out, t)
        except (subprocess.SubprocessError, OSError, ValueError) as e:
            print("link check failed:", e, flush=True)
        time.sleep(1)


tone_node = None  # chicco_tone's id, looked up again only when a set fails


def set_tone(v):
    """Sets the filter for slider level v; never raises (the slider must keep working)."""
    global last
    last = v
    lp, hp = freqs(v)
    set_params(f'"lp:Freq" {lp:.0f} "hp:Freq" {hp:.0f}', f"tone {v}: low-pass {lp:.0f} Hz, high-pass {hp:.0f} Hz")


def set_params(pairs, what):
    """Sets controls of the filter-chain; never raises."""
    global tone_node
    params = f"{{ params = [ {pairs} ] }}"
    for _ in range(2):
        try:
            if tone_node is None:
                tone_node = nodes()[0].get("chicco_tone")
            if tone_node is None:
                return
            r = subprocess.run(["pw-cli", "s", str(tone_node), "Props", params],
                               capture_output=True, text=True, timeout=5)
            if r.returncode == 0 and "rror" not in r.stdout + r.stderr:
                print(f"{time.strftime('%T')} {what}", flush=True)
                return
        except (subprocess.SubprocessError, OSError) as e:
            print("tone: set failed:", e, flush=True)
        tone_node = None  # the filter restarted: look it up again


def main():
    threading.Thread(target=keep_linked, daemon=True).start()
    cc = re.compile(r"Control change\s+15, controller %d, value (\d+)" % TONE_CC)
    while True:
        p = subprocess.Popen(["aseqdump", "-p", SOURCE], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                             text=True, bufsize=1)
        for line in p.stdout:
            m = cc.search(line)
            if m:
                try:
                    set_tone(int(m.group(1)))
                except Exception as e:  # noqa: BLE001 - never die: the filter would stay where it is
                    print("tone: error:", e, flush=True)
        p.wait()
        time.sleep(1)  # the port isn't there yet: the bridge is starting


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(0)
