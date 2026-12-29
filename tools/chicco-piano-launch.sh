#!/usr/bin/env bash
# Run by tools/chicco-piano.desktop: starts (or restarts) chicco-piano.service,
# linking the unit first if it isn't; with "stop", stops it. Never enables it.
# The cassette deck (tape-listen.service) is hooked to it, so it starts and stops along.
set -u
if [ "${1:-}" = stop ]; then
    systemctl --user stop chicco-piano && msg="Synth and bridge stopped"
else
    tools=$(dirname "$(realpath "$0")")
    systemctl --user cat chicco-piano >/dev/null 2>&1 ||
        systemctl --user link "$tools/chicco-piano.service"
    systemctl --user is-enabled --quiet tape-listen 2>/dev/null ||
        systemctl --user enable "$tools/tape-listen.service"
    systemctl --user restart chicco-piano && msg="Synth and bridge started"
fi
notify-send -i audio-x-generic "Chicco Piano" "${msg:-Failed, see journalctl --user -u chicco-piano}"
