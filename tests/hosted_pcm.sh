#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
MODE=${1:-test}
case "$MODE" in
    test|sanitize|sanitize-sdl) ;;
    *) echo "Use test, sanitize or sanitize-sdl" >&2; exit 1 ;;
esac
pkg-config --atleast-version=3.2.2 sdl3 || {
    echo "SDL3 >= 3.2.2 development libraries required" >&2
    exit 1
}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
FLAGS="-O2 -g"
if [ "$MODE" != test ]; then
    FLAGS="$FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
fi
if [ "$MODE" = sanitize-sdl ]; then
    FLAGS="$FLAGS -shared-libasan"
    export LD_LIBRARY_PATH="$(clang -print-resource-dir)/lib/linux${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
# Intentional splitting of compiler and pkg-config flags.
clang++ -std=c++17 $FLAGS -Wall -Wextra -Werror tests/hosted_pcm.cpp $(pkg-config --cflags --libs sdl3) -o "$OUT/hosted-pcm"
SDL_AUDIO_DRIVER=dummy timeout 30 "$OUT/hosted-pcm"
