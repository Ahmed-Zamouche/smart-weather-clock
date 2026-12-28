#!/usr/bin/env bash
# Builds the SmartClock host simulator into .pio/build/sim/smartclock-sim (Linux / macOS / WSL).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
OUT_DIR="$ROOT/.pio/build/sim"
OUT_BIN="$OUT_DIR/smartclock-sim"
mkdir -p "$OUT_DIR"
VERSION="$(sed -n 's/.*-DFW_VERSION=\\"\([^\\]*\)\\".*/\1/p' "$ROOT/platformio.ini")"
CXX="${CXX:-g++}"
"$CXX" -std=c++17 -O2 -Wall -Wextra -DFW_VERSION="\"${VERSION:-1.0.0}\"" \
  -I "$ROOT/test/pc/sim/shims" -I "$ROOT/test/pc/sim" -I "$ROOT/include" \
  -I "$ROOT/.pio/libdeps/smartclock/ArduinoJson/src" \
  "$ROOT/test/pc/sim/sim_main.cpp" \
  "$ROOT/test/pc/sim/sim_runtime.cpp" \
  "$ROOT/src/lcd.cpp" \
  "$ROOT/src/fonts_gen.cpp" \
  "$ROOT/src/i18n.cpp" \
  "$ROOT/src/settings_model.cpp" \
  "$ROOT/src/settings.cpp" \
  "$ROOT/src/ui.cpp" \
  "$ROOT/src/media.cpp" \
  "$ROOT/src/weather.cpp" \
  "$ROOT/src/web_pages.cpp" \
  "$ROOT/src/web.cpp" \
  -pthread -o "$OUT_BIN"
echo "Built: $OUT_BIN"
