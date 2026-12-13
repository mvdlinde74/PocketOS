#!/bin/sh
set -eu
TARGET=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET/../../../.." && pwd)
cd "$ROOT"
CXX=${CXX:-clang++}
OUT=${WEB_BUILD_DIR:-"$ROOT/src/platform/atum/build/web"}
mkdir -p "$OUT"
OUT=$(CDPATH= cd -- "$OUT" && pwd)
DEPS=${WEB_DEPS_DIR:-"$OUT/deps"}
mkdir -p "$DEPS"
DEPS=$(CDPATH= cd -- "$DEPS" && pwd)
get() {
    if [ ! -d "$DEPS/$1" ]; then
        git clone --no-checkout "https://github.com/vincentteuben/$2.git" "$DEPS/$1"
        git -C "$DEPS/$1" checkout --detach "$3"
    fi
}
get atum atum 4892f7fa0c927e933148eaf86b6be623a5d367bf
get raith raith 9416ec6d4ca750ca80d241a967e30ceae96ee095
get contracts PocketOS-Contracts b84042492a00d497d0939b10d534b3abf23e6bcb
check() { [ "$(git hash-object "$DEPS/$1")" = "$2" ] || { echo "Dependency mismatch: $1" >&2; exit 1; }; }
check atum/include/Bootloader.h 91c3b19f5edd2b526474075e456e022a59f08fbf
check atum/tools/wasm_burner.cpp 8ef9226aae2afa16d2d185c23731e8fa8f20f5ed
check raith/include/raith.h 781a3cfc160167dee16be0533b900424e26a7842
check raith/include/raith_pixels.h 63b5a06b2a1ee292ed2694e88510a2d59f7c38d2
check raith/kernel/web.cpp e0bcd1fba35595fd3b80afd88747a75991418332
check raith/llm/freestanding/string.h 1610074b63e34372e4ef02e9363d425b31a64257
check contracts/Display.h 63eb7731800e021012bf4ce2ff642689af712d9c
check contracts/Touch.h 3f9f636a1ce53f2e35c870f441d5a5f93de0779a
ROOT=.
. ./src/sources.sh
CORE=$(printf '%s\n' $POCKETOS_CORE_SOURCES | grep -v '/performance.cpp$' | tr '\n' ' ')
"$CXX" --target=wasm32 -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti \
    -fno-threadsafe-statics -fno-use-cxa-atexit -nostdlib -ffunction-sections -fdata-sections \
    -DPOCKET_OS_FREESTANDING=1 -I"$TARGET" -Isrc $CORE $POCKETOS_RESOURCE_SOURCES \
    $POCKETOS_RUNTIME_SOURCES $POCKETOS_APP_SOURCES src/drivers/video.cpp src/drivers/register.cpp \
    src/services/video.cpp src/services/theme.cpp src/services/register.cpp \
    "$TARGET/pocketos.cpp" "$TARGET/runtime.cpp" -Wl,--no-entry -Wl,--export-memory \
    -Wl,--export=__wasm_call_ctors -Wl,--export=kernel -Wl,--export=pocket_frame \
    -Wl,--export=pocket_pixels -Wl,--export=pocket_blits -Wl,--export=pocket_active \
    -Wl,--strip-all -o "$OUT/pocketos.wasm"
# Same upstream RAITH web kernel, target dimensions only.
sed 's/W=1280,H=720/W=800,H=480/' "$DEPS/raith/kernel/web.cpp" > "$OUT/raith.cpp"
"$CXX" --target=wasm32 -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti -nostdlib \
    -I"$DEPS/raith/include" -I"$DEPS/raith/llm/freestanding" -I"$DEPS/contracts" \
    "$OUT/raith.cpp" -Wl,--no-entry -Wl,--export-memory -Wl,--strip-all \
    -Wl,--export=kernel -Wl,--export=raith_frame -Wl,--export=raith_width \
    -Wl,--export=raith_height -Wl,--export=raith_pixels -o "$OUT/raith.wasm"
"$CXX" --target=wasm32 -std=c++11 -O2 -ffreestanding -fno-exceptions -fno-rtti -nostdlib \
    -I"$DEPS/atum/include" "$DEPS/atum/tools/wasm_burner.cpp" \
    -Wl,--no-entry -Wl,--export-memory -Wl,--strip-all -Wl,--export=burner_tx \
    -Wl,--export=burner_rx -Wl,--export=burner_capacity -Wl,--export=burner_write \
    -Wl,--export=burner_read -Wl,--export=burner_boot -Wl,--export=burner_result -o "$OUT/burner.wasm"
python3 "$TARGET/render.py" "$OUT" --pack
node "$TARGET/test.cjs" "$OUT"
python3 "$TARGET/render.py" "$OUT"
printf 'Browser demo: %s\n' "$OUT/fountain.html"
