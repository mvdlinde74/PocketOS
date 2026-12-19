#!/bin/sh
# Real PocketGUI object methods with deterministic platform-free primitives.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT HUP INT TERM
FLAGS=
case "${1:-normal}" in
  normal) ;;
  sanitize) FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" ;;
  *) echo "usage: $0 [normal|sanitize]" >&2; exit 2 ;;
esac
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic $FLAGS \
    -Isrc -Isrc/platform/raith_null src/core/gui_objects.cpp tests/pocketgui_components.cpp -o "$OUT/test"
"$OUT/test"
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic $FLAGS \
    -Isrc -Isrc/platform/raith_null src/core/gui_objects.cpp tests/pocketgui_riddim_workspace.cpp -o "$OUT/riddim_workspace"
"$OUT/riddim_workspace"
