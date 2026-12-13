#!/bin/sh
set -eu
TARGET=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET/../../.." && pwd)
cd "$ROOT"
MODE=${1:-run}
case "$MODE" in run|build|test) ;; *) echo "Use run, build or test" >&2; exit 1;; esac
[ "$(uname -s):$(uname -m)" = Linux:x86_64 ] || { echo "RAITH Linux requires Linux x86_64"; exit 1; }
pkg-config --exists sdl3 || { echo "SDL3 development libraries required (pkg-config sdl3)"; exit 1; }
OUT="$TARGET/build"
mkdir -p "$OUT"
get() {
    if [ ! -d "$OUT/$1" ]; then
        git clone --no-checkout "https://github.com/vincentteuben/$2.git" "$OUT/$1"
        git -C "$OUT/$1" checkout --detach "$3"
    fi
    [ "$(git -C "$OUT/$1" rev-parse HEAD)" = "$3" ] && [ -z "$(git -C "$OUT/$1" status --porcelain --untracked-files=all)" ]
}
get raith raith 14ac0860b90aac4eb345ae08c9ade40f991dd779
get contracts PocketOS-Contracts 063d75f391faf867a241f6aace271fb7f73f171f
get atum atum 235cc76ee0e51faa3487a875a4f2c26d9e31c93a
ROOT=.
. ./src/sources.sh
"${CXX:-clang++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL -DPOCKETOS_RAITH_LINUX \
    -Isrc -I"$TARGET" -I"$OUT/raith/include" -I"$OUT/contracts" -I"$OUT/atum/include" $(pkg-config --cflags sdl3) \
    $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES "$TARGET/../raith_null/main.cpp" \
    "$OUT/atum/src/target/posix/bootloader.cpp" $(pkg-config --libs sdl3) -o "$OUT/PocketOS-RAITH"
cd "$OUT"
if [ "$MODE" = build ]; then exit 0; fi
if [ "$MODE" = test ]; then
    RUN=$(mktemp -d)
    trap 'rm -rf "$RUN"' EXIT HUP INT TERM
    cd "$RUN"
    "$OUT/PocketOS-RAITH" --install
    sha256sum raith-boot.bin > boot.sha256
    for run in 1 2; do
        SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 90 "$OUT/PocketOS-RAITH" --smoke </dev/null
        sha256sum -c boot.sha256
        test -s pocketos-files.rfs
    done
    cp launcher.ppm fountain.ppm hello.ppm "$OUT/"
    exit 0
fi
if [ ! -e raith-boot.bin ]; then ./PocketOS-RAITH --install; fi
exec ./PocketOS-RAITH
