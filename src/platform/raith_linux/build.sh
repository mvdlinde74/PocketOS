#!/bin/sh
set -eu
TARGET=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET/../../.." && pwd)
cd "$ROOT"
MODE=${1:-run}
case "$MODE" in run|build|test|sanitize) ;; *) echo "Use run, build, test or sanitize" >&2; exit 1;; esac
[ "$(uname -s):$(uname -m)" = Linux:x86_64 ] || { echo "RAITH Linux requires Linux x86_64"; exit 1; }
pkg-config --atleast-version=3.2.2 sdl3 || { echo "SDL3 >= 3.2.2 development libraries required (audio gain fix)"; exit 1; }
OUT="$TARGET/build"
mkdir -p "$OUT"
get() {
    if [ ! -d "$OUT/$1" ]; then
        git clone --no-checkout "https://github.com/vincentteuben/$2.git" "$OUT/$1"
        git -C "$OUT/$1" checkout --detach "$3"
    fi
    [ "$(git -C "$OUT/$1" rev-parse HEAD)" = "$3" ] && [ -z "$(git -C "$OUT/$1" status --porcelain --untracked-files=all)" ]
}
get raith-ecade94 raith ecade94f47cfa7d60a996b05a2577bf8e372f041
get contracts-dfc7450 PocketOS-Contracts dfc745064b8c35850cfd7b109e4a51248aeea5d0
get atum atum 235cc76ee0e51faa3487a875a4f2c26d9e31c93a
get demo Demo 459c9fabc9bf0221f3f61367e2a2a23c059c7b6b
ROOT=.
. ./src/sources.sh
FLAGS=-O2
if [ "$MODE" = test ]; then FLAGS="-O2 -g"; fi
BIN=PocketOS-RAITH
LOADER_FLAGS=
LINK_FLAGS=
if [ "$MODE" = sanitize ]; then
    FLAGS="-O2 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
    BIN=PocketOS-RAITH-SAN
    if [ "${POCKETOS_SHARED_ASAN:-0}" = 1 ]; then LINK_FLAGS=-shared-libasan; fi
    # The validated raw BOOT entry has no Clang function-type metadata.
    # Keep ASan and all other UBSan checks on the loader, and every check on the OS.
    LOADER_FLAGS=-fno-sanitize=function
    export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
    export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
fi
# Build the pinned original desktop Demo as its own library so RASTA's
# concrete Display type stays distinct from the PocketOS hardware contract.
DEMO_BUILD="$OUT/demo-build-$BIN"
cmake -S "$OUT/demo" -B "$DEMO_BUILD" -DDEMO_HEADLESS=ON \
    -DBUILD_SHARED_LIBS=OFF -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_COMPILER="${CXX:-clang++}" -DCMAKE_CXX_FLAGS="$FLAGS"
cmake --build "$DEMO_BUILD" --target logo --parallel 2
"${CXX:-clang++}" -std=c++17 $FLAGS $LOADER_FLAGS -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL \
    -I"$OUT/atum/include" -c "$OUT/atum/src/target/posix/bootloader.cpp" -o "$OUT/$BIN-bootloader.o"
"${CXX:-clang++}" -std=c++17 $FLAGS -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL -DPOCKETOS_RAITH_LINUX \
    -Isrc -I"$TARGET" -I"$OUT" -I"$OUT/raith-ecade94/include" -I"$OUT/contracts-dfc7450" -I"$OUT/atum/include" $(pkg-config --cflags sdl3) \
    $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES "$TARGET/../raith_null/main.cpp" \
    "$OUT/$BIN-bootloader.o" "$DEMO_BUILD/liblogo.a" "$DEMO_BUILD/_deps/tinyxml2-build/libtinyxml2.a" $LINK_FLAGS $(pkg-config --libs sdl3) -lz -o "$OUT/$BIN"
cd "$OUT"
if [ "$MODE" = build ]; then exit 0; fi
if [ "$MODE" = test ] || [ "$MODE" = sanitize ]; then
    RUN=$(mktemp -d)
    trap 'rm -rf "$RUN"' EXIT HUP INT TERM
    cd "$RUN"
    python3 "$TARGET/../../../tests/hosted_resource_import.py" "$OUT/$BIN"
    "$OUT/$BIN" --install
    sha256sum raith-boot.bin > boot.sha256
    for mode in --smoke --smoke-restart; do
        RAITH_TRACE_TEARDOWN=1 SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy timeout 180 "$OUT/$BIN" "$mode" </dev/null
        sha256sum -c boot.sha256
        test -s pocketos-files.rfs
        python3 - <<'PY'
import pathlib,struct,zlib
p=pathlib.Path("screenshots/screenshot-000001.png").read_bytes()
assert p[:8]==b"\x89PNG\r\n\x1a\n"
offset=8
data=b""
while offset<len(p):
    n,kind=struct.unpack_from(">I4s",p,offset)
    body=p[offset+8:offset+8+n]
    assert zlib.crc32(kind+body)==struct.unpack_from(">I",p,offset+8+n)[0]
    if kind==b"IHDR":
        assert struct.unpack(">IIBBBBB",body)==(800,480,8,2,0,0,0)
    if kind==b"IDAT": data+=body
    offset+=12+n
raw=zlib.decompress(data)
assert len(raw)==480*(800*3+1)
assert all(raw[y*2401]==0 for y in range(480))
ppm=pathlib.Path("screenshot-reference.ppm").read_bytes()
assert ppm==b"P6\n800 480\n255\n"+b"".join(raw[y*2401+1:(y+1)*2401] for y in range(480))
print("F7 PNG independently decoded and matches RGB565 display PASS")
PY
        rm -r screenshots
    done
    cp raith-boot.bin trusted.bin
    printf '\377' | dd of=raith-boot.bin bs=1 seek=12 count=1 conv=notrunc status=none
    status=0
    "$OUT/$BIN" --smoke </dev/null || status=$?
    if [ "$status" -ne 5 ]; then
        echo "FAIL: corrupt boot image expected exit 5, got $status" >&2
        exit 1
    fi
    echo "ATUM corrupt image: explicit rejection PASS"
    mv trusted.bin raith-boot.bin
    sha256sum -c boot.sha256
    cp launcher.ppm fountain.ppm hello.ppm spectacle.ppm "$OUT/"
    exit 0
fi
if [ ! -e raith-boot.bin ]; then ./PocketOS-RAITH --install; fi
exec ./PocketOS-RAITH
