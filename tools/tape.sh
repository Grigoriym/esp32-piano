#!/usr/bin/env bash
# The cassette deck through the PC's speakers, and its levels on http://127.0.0.1:21930/.
# Starts and stops with the piano (tape-listen.service); this is for the tape alone:
#   tools/tape.sh        start (again), waits for the ESP32 when unplugged
#   tools/tape.sh stop   stop, e.g. before flashing tape-in/ (a piano start starts it again)
#   tools/tape.sh run    what the service runs
# Log: journalctl --user -u tape-listen
set -euo pipefail
cd "$(dirname "$(realpath "$0")")/.."

case "${1:-}" in
run)
    PORT=${PORT:-/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0} # the deck's DevKit (CH340)
    PY=$(ls "$HOME"/.espressif/python_env/idf*_env/bin/python | tail -1) # has pyserial
    exec "$PY" -u tools/tape_listen.py --page --port "$PORT"
    ;;
stop)
    systemctl --user stop tape-listen
    ;;
*)
    systemctl --user is-enabled --quiet tape-listen 2>/dev/null ||
        systemctl --user enable "$PWD/tools/tape-listen.service"
    systemctl --user restart tape-listen
    echo "playing; levels: http://127.0.0.1:21930/"
    ;;
esac
