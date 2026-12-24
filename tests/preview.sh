#!/usr/bin/env bash
# Draws designs without the game: builds tests/preview.cpp for Linux, which runs Speedometer against stand-ins for
# ViceHook and writes each frame's draw calls as JSON; tests/render.py paints them as PNGs, and a contact sheet.
#   bash tests/preview.sh [out folder] [only cases whose file name has this in it]
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:-build/preview}
mkdir -p "$out" /tmp/speedo-preview
clang++ -std=c++17 -O1 -fdeclspec -w -D__fastcall= -D__stdcall= -idirafter src/compat -Isdk/vicehook/inc -Isrc \
  tests/preview.cpp -o /tmp/speedo-preview/preview
/tmp/speedo-preview/preview "$out" "${2:-}"
python3 tests/render.py "$out" "$out" "${2:-}"
