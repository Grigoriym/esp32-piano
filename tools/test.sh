#!/usr/bin/env bash
# Builds and runs the host (PC) unit tests in test/ with gcc: the pure logic
# from main/ and tools/ (matrix, keymap, demo, ui...), no ESP32 needed. Same shape as mukklet's.
# Needs IDF_PATH (for the Unity test framework ESP-IDF ships).
set -euo pipefail
cd "$(dirname "$0")/.."

. tools/idf_env.sh
: "${IDF_PATH:?source ~/esp/esp-idf/export.sh first (Unity comes from ESP-IDF)}"
UNITY="$IDF_PATH/components/unity/unity/src"

OUT=build/host_tests
mkdir -p "$OUT"
CFLAGS=(-std=gnu17 -Wall -Wextra -Werror -g -fsanitize=address,undefined -fno-omit-frame-pointer
        -Imain -Itools -Itest -I"$UNITY")

# test_<name>.c tests main/<name>.c, plus any pure sources it calls into.
extra_sources() {
    case "$1" in
        test_beat_edit | test_beat_line) echo main/rhythm.c ;;
        test_font) echo main/font_data.c ;;
        test_canvas) echo main/font.c main/font_data.c ;;
        test_ui) echo main/canvas.c main/font.c main/font_data.c main/chord.c ;;
        test_ui_wire) echo main/ui.c main/canvas.c main/font.c main/font_data.c main/chord.c main/keymap.c main/rhythm.c ;;
        test_looper) echo main/mixer.c ;;
        test_fx) echo main/mixer.c ;;
        test_deck_player) echo main/deck.c main/looper.c main/mixer.c main/rhythm.c ;;
        test_take) echo main/fx.c main/looper.c main/mixer.c ;;
    esac
}

failed=0
for t in test/test_*.c; do
    name=$(basename "$t" .c)
    src="main/${name#test_}.c"
    [ -f "$src" ] || src="tools/${name#test_}.c" # the PC's own pure parts
    # shellcheck disable=SC2046 # word splitting of the list is intended
    gcc "${CFLAGS[@]}" "$t" "$src" $(extra_sources "$name") "$UNITY/unity.c" -lm -o "$OUT/$name"
    echo "== $name"
    "$OUT/$name" || failed=1
done
echo "== test_beats.py"
python3 test/test_beats.py || failed=1
exit $failed
