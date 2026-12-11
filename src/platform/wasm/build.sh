#!/bin/sh
set -eu
T=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$T/../../.." && pwd)
. "$ROOT/src/sources.sh"
mkdir -p "$T/build"
# Performance uses hosted allocation; this POC does not enable its app.
CORE=$(printf '%s' "$POCKETOS_CORE_SOURCES" | sed "s|$ROOT/src/core/performance.cpp ||")
${CXX:-clang++} --target=wasm32 -std=c++17 -Oz -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit -ffunction-sections -fdata-sections -DPOCKET_OS_FREESTANDING=1 -I"$T" -I"$ROOT/src" -nostdlib -Wl,--no-entry -Wl,--gc-sections -Wl,--export-memory -Wl,-z,stack-size=131072 -Wl,--export=boot -Wl,--export=tick -Wl,--export=framebuffer -Wl,--export=width -Wl,--export=height -Wl,--export=touch -Wl,--export=command_buffer -Wl,--export=command -Wl,--export=console_count -Wl,--export=console_line $CORE $POCKETOS_RESOURCE_SOURCES $POCKETOS_RUNTIME_SOURCES $POCKETOS_APP_SOURCES "$ROOT/src/drivers/video.cpp" "$ROOT/src/drivers/input.cpp" "$ROOT/src/drivers/register.cpp" "$ROOT/src/services/video.cpp" "$ROOT/src/services/theme.cpp" "$ROOT/src/services/input.cpp" "$ROOT/src/services/register.cpp" "$ROOT/src/platform/freestanding/runtime.cpp" "$T/platform_wasm.cpp" -o "$T/build/pocketos.wasm"
