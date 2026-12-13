#!/bin/sh
set -eu
TARGET=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET/../../.." && pwd)
cd "$ROOT"
[ "$(uname -s):$(uname -m)" = Linux:x86_64 ] || { echo "RAITH NULL requires Linux x86_64"; exit 1; }
OUT="$TARGET/build"
mkdir -p "$OUT"
get() {
    if [ ! -d "$OUT/$1" ]; then git clone --no-checkout "https://github.com/vincentteuben/$2.git" "$OUT/$1"; git -C "$OUT/$1" checkout --detach "$3"; fi
    [ "$(git -C "$OUT/$1" rev-parse HEAD)" = "$3" ] && [ -z "$(git -C "$OUT/$1" status --porcelain --untracked-files=all)" ]
}
get raith raith 6cbb2ba15430d18d16ed7cdb4096d8f810532487
get contracts PocketOS-Contracts 063d75f391faf867a241f6aace271fb7f73f171f
get atum atum 235cc76ee0e51faa3487a875a4f2c26d9e31c93a
ROOT=.
. ./src/sources.sh
"${CXX:-clang++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL \
    -Isrc -I"$TARGET" -I"$OUT/raith/include" -I"$OUT/contracts" -I"$OUT/atum/include" \
    $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES "$TARGET/main.cpp" \
    "$OUT/atum/src/target/posix/bootloader.cpp" -o "$OUT/PocketOS-RAITH-NULL"
cd "$OUT"
rm -f storage.bin launcher.ppm fountain.ppm hello.ppm
./PocketOS-RAITH-NULL
