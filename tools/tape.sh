#!/usr/bin/env bash
# The cassette deck through the PC's speakers, and its levels on http://127.0.0.1:21930/.
#   tools/tape.sh        start (again); runs until the PC restarts, waits for the ESP32 when unplugged
#   tools/tape.sh stop   stop, e.g. before flashing tape-in/
# Log: journalctl --user -u tape-listen
set -euo pipefail
cd "$(dirname "$0")/.."

PORT=${PORT:-/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0} # the deck's DevKit (CH340)
PY=$(ls "$HOME"/.espressif/python_env/idf*_env/bin/python | tail -1) # has pyserial

systemctl --user stop tape-listen 2>/dev/null || true
systemctl --user reset-failed tape-listen 2>/dev/null || true
if [ "${1:-}" = stop ]; then exit 0; fi
systemd-run --user --quiet --unit=tape-listen --description="Cassette deck sound to the PC speakers" \
    -p Restart=always -p RestartSec=2 -p StartLimitIntervalSec=0 -p WorkingDirectory="$PWD" \
    "$PY" -u tools/tape_listen.py --page --port "$PORT"
echo "playing; levels: http://127.0.0.1:21930/"
