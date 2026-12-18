#!/usr/bin/env bash
# Builds and runs the host-side clock settings and language tests.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${TMPDIR:-/tmp}/smartclock-test-clock.$$"
g++ -std=c++17 -Wall -Wextra -O1 \
  -I "$ROOT/test/pc" -I "$ROOT/include" -I "$ROOT/.pio/libdeps/smartclock/ArduinoJson/src" \
  "$ROOT/test/pc/test_clock.cpp" "$ROOT/src/settings_model.cpp" "$ROOT/src/i18n.cpp" -o "$OUT"
trap 'rm -f "$OUT"' EXIT
"$OUT"
