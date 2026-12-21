#!/bin/sh
set -eu
TARGET=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET/../../../.." && pwd)
cd "$ROOT"
WEB="$ROOT/src/platform/atum/web"
OUT="$ROOT/src/platform/atum/build/interactive"
mkdir -p "$OUT"
rm -f "$OUT/pocketos.html"
# Keep the accepted FOUNTAIN target and its pin checks unchanged.
WEB_BUILD_DIR="$OUT/base" sh "$WEB/build.sh"
cp "$OUT/base/burner.wasm" "$OUT/base/raith.wasm" "$OUT/"
ROOT=.
. ./src/sources.sh
CORE=$POCKETOS_CORE_SOURCES
"${CXX:-clang++}" --target=wasm32 -std=c++17 -O2 -ffreestanding -fno-exceptions -fno-rtti \
    -fno-threadsafe-statics -fno-use-cxa-atexit -nostdlib -ffunction-sections -fdata-sections \
    -DPOCKET_OS_FREESTANDING=1 -I"$TARGET" -I"$WEB" -Isrc $CORE $POCKETOS_RESOURCE_SOURCES \
    $POCKETOS_RUNTIME_SOURCES $POCKETOS_APP_SOURCES \
    src/drivers/video.cpp src/drivers/input.cpp src/drivers/audio.cpp src/drivers/storage.cpp src/drivers/sensors.cpp src/drivers/network.cpp src/drivers/register.cpp \
    src/services/video.cpp src/services/input.cpp src/services/audio.cpp src/services/storage.cpp src/services/theme.cpp src/services/logging.cpp src/services/datetime.cpp src/services/orientation.cpp src/services/power.cpp src/services/network.cpp src/services/register.cpp \
    "$TARGET/pocketos.cpp" "$TARGET/allocator.cpp" "$WEB/runtime.cpp" -Wl,--no-entry -Wl,-z,stack-size=262144 -Wl,--export-memory -Wl,--strip-all \
    -Wl,--export=__wasm_call_ctors -Wl,--export=kernel -Wl,--export=pocket_frame \
    -Wl,--export=pocket_suspend_audio -Wl,--export=pocket_pixels -Wl,--export=pocket_blits -Wl,--export=pocket_active \
    -Wl,--export=pocket_keyboard_present -Wl,--export=pocket_text_focus -Wl,--export=pocket_text_key -Wl,--export=pocket_keys -Wl,--export=pocket_action -Wl,--export=pocket_input_probe -Wl,--export=pocket_touch -Wl,--export=pocket_count -Wl,--export=pocket_alert \
    -Wl,--export=pocket_network_status -Wl,--export=pocket_power_percent -Wl,--export=pocket_power_charging -Wl,--export=pocket_imu_ready -Wl,--export=pocket_imu_roll -Wl,--export=pocket_heap_test -Wl,--export=pocket_perf_complete -Wl,--export=pocket_clock_text -Wl,--export=pocket_ipc_payload -Wl,--export=pocket_reset -Wl,--export=pocket_command_buffer -Wl,--export=pocket_command \
    -o "$OUT/pocketos.wasm"
python3 "$WEB/render.py" "$OUT" --pack
node "$TARGET/audio-test.cjs"
node "$TARGET/test.cjs" "$OUT"
python3 "$TARGET/render.py" "$OUT"
printf 'Interactive candidate: %s\n' "$OUT/pocketos.html"
