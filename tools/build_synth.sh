#!/usr/bin/env bash
# Builds tools/chicco_synth.c into build-host/ if it changed (pc_synth.sh, render_riffs.py). It links the
# installed libraries directly: Ubuntu's -dev packages aren't needed.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=build-host/chicco_synth
LIB=/usr/lib/x86_64-linux-gnu
mkdir -p build-host
if [ -x "$OUT" ] && [ -z "$(find tools/chicco_synth.c main/deck.h main/fx.h main/keymap.h main/mixer.h -newer "$OUT")" ]; then exit 0; fi
gcc -O2 -Wall -Wextra -Werror -o "$OUT" tools/chicco_synth.c "$LIB/libfluidsynth.so.3" "$LIB/libpipewire-0.3.so.0" -lm
