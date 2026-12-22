# shellcheck shell=bash
# Sourced by test.sh, lint.sh and size_check.sh: ESP-IDF's environment when the shell hasn't got it. Without it
# they stopped before the first test, which read as "no failures" through a grep (2026-11-08, again 2026-12-22).
if [ -z "${IDF_PATH:-}" ] && [ -f "$HOME/esp/esp-idf/export.sh" ]; then
    set +eu
    # shellcheck disable=SC1091
    . "$HOME/esp/esp-idf/export.sh" >/dev/null 2>&1
    set -eu
fi
