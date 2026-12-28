#!/usr/bin/env bash
# PC side of direction A: FluidSynth (tools/chicco_synth.c), the WiFi
# bridge (tools/piano_bridge.c, ALSA port "Chicco Piano") and the route
# between them. Checked once a second, so a restarted synth gets routed again.
# Run by tools/chicco-piano.service, started on demand by the app-menu launcher
# (never at login); by hand: tools/pc_synth.sh (Ctrl+C stops).
set -u
cd "$(dirname "$0")/.."
SF2=${SF2:-/usr/share/sounds/sf2/FluidR3_GM.sf2}
# The toy's ESP32 on the USB cable: MIDI comes that way. The bridge holds it exclusively: stop the service to
# flash. The name is this one board's (another board may be plugged in too): after swapping the board, put the new
# one here (ls /dev/serial/by-id), or there is no sound and the toy's log stays empty.
#   ELEGOO DevKit (CP2102): /dev/serial/by-id/usb-Silicon_Labs_CP2102_USB_to_UART_Bridge_Controller_0001-if00-port0;
#   every CP2102 board calls itself 0001, so only one of them at a time.
#   ESP32-S3 (CH343): /dev/serial/by-id/usb-1a86_USB_Single_Serial_<its number>-if00; board 1 5C83001918, board 2 5CBC068881, board 3 5CBC067413
CABLE=${CABLE:-/dev/serial/by-id/usb-1a86_USB_Single_Serial_5CBC068881-if00}

BRIDGE_SRC=(tools/piano_bridge.c tools/deck_player.c main/deck.c main/ui_wire.c)
if [ ! -x build-host/piano_bridge ] || [ -n "$(find "${BRIDGE_SRC[@]}" tools/deck_player.h main/deck.h main/ui_wire.h main/ui.h main/keymap.h main/mixer.h -newer build-host/piano_bridge)" ]; then
    mkdir -p build-host
    gcc -O2 -Wall -o build-host/piano_bridge "${BRIDGE_SRC[@]}" -lasound -lpthread -lusb-1.0 || exit 1
fi

tools/build_synth.sh || exit 1

CAT=build-host/cat.sf2
if [ ! -f "$CAT" ] || [ tools/gen_cat_sf2.py -nt "$CAT" ] || [ -n "$(find tools/sounds -name '*.wav' -newer "$CAT")" ]; then
    python3 tools/gen_cat_sf2.py "$CAT" || exit 1
fi

KIT=build-host/edm_kit.sf2
if [ ! -f "$KIT" ] || [ tools/gen_edm_kit_sf2.py -nt "$KIT" ]; then
    python3 tools/gen_edm_kit_sf2.py "$KIT" || exit 1
fi

GROWL=build-host/growl.sf2
if [ ! -f "$GROWL" ] || [ tools/gen_growl_sf2.py -nt "$GROWL" ]; then
    python3 tools/gen_growl_sf2.py "$GROWL" || exit 1
fi

# The TONE slider's DJ filter (tools/tone.conf, tools/tone.py): a sink FluidSynth is linked into.
pipewire -c "$PWD/tools/tone.conf" >/dev/null 2>&1 &
TONE_PW=$!
# Restarted if it ever dies: the filter would stay where it was (2026-12-17, stuck muffled).
(while true; do python3 tools/tone.py; sleep 1; done) &
TONE=$!
# The toy's Spectrum screen, down the cable through the bridge (tools/scope.py). It needs numpy, which
# the service's /usr/bin/python3 hasn't: linuxbrew's python3 has it.
SCOPE_PY=/home/linuxbrew/.linuxbrew/bin/python3
[ -x "$SCOPE_PY" ] || SCOPE_PY=python3
(while true; do "$SCOPE_PY" tools/scope.py; sleep 1; done) &
SCOPE=$!

# FluidSynth's library with Drive per layer (tools/chicco_synth.c: reverb room, period size, glide mode).
build-host/chicco_synth -g 0.4 "$SF2" "$CAT" "$KIT" "$GROWL" &
SYNTH=$!
build-host/piano_bridge chicco-piano.local "$CABLE" &
BRIDGE=$!
# docs/live.html, what plays, at http://127.0.0.1:21929/ (not watched: the sound doesn't need it).
python3 tools/live_server.py >/dev/null 2>&1 &
LIVE=$!
trap 'pkill -P $TONE 2>/dev/null; pkill -P $SCOPE 2>/dev/null; kill $SYNTH $BRIDGE $LIVE $TONE $SCOPE $TONE_PW 2>/dev/null' EXIT

client() { aconnect -l | sed -nE "s/^client ([0-9]+): '$1.*/\1/p" | head -1; }

while kill -0 $SYNTH 2>/dev/null && kill -0 $BRIDGE 2>/dev/null; do
    synth=$(client 'FLUID Synth')
    toy=$(client 'Chicco Piano')
    # Port 0 the toy, 1 and 2 the Hercules' decks (tools/deck_player.c), each to 16 channels of the synth.
    # The decks first: the bridge says HELLO as soon as port 0 is routed.
    for port in 1 2 0; do
        [ -n "$synth" ] && [ -n "$toy" ] || break
        aconnect "$toy:$port" "$synth:$port" 2>/dev/null && echo "$(date +%T) toy $toy:$port -> synth $synth:$port"
    done
    read -rt 1 <> <(:) || true
done
# One of the two died: fail, so systemd restarts the pair.
exit 1
