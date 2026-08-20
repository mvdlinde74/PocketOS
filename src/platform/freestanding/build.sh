#!/bin/sh
# CRT-free compiler/linker validation target.

set -u

TARGET_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET_DIR/../../.." && pwd)
CXX="${CXX:-clang++}"
BUILD="$TARGET_DIR/build"
COMMON="-std=c++17 -Wall -Wextra -Werror -pedantic -O2 -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -fno-threadsafe-statics -fno-use-cxa-atexit -ffunction-sections -fdata-sections -DPOCKET_OS_FREESTANDING=1 -I$ROOT/src -I$TARGET_DIR"

fail(){ echo; echo "ERROR [$1]: $2"; exit 1; }
command -v "$CXX" >/dev/null 2>&1 || fail preflight "$CXX not found"
command -v nm >/dev/null 2>&1 || fail preflight "nm not found"

SOURCES="\
$ROOT/src/pocketos/core/registry.cpp $ROOT/src/pocketos/core/graphics.cpp $ROOT/src/pocketos/core/logging.cpp \
$ROOT/src/pocketos/core/contexts.cpp $ROOT/src/pocketos/core/context.cpp $ROOT/src/pocketos/core/animation.cpp $ROOT/src/pocketos/core/boot.cpp \
$ROOT/src/pocketos/core/gui.cpp $ROOT/src/pocketos/core/gui_objects.cpp $ROOT/src/pocketos/core/shell.cpp $ROOT/src/pocketos/core/repl.cpp \
$ROOT/src/pocketos/core/bridge.cpp $ROOT/src/pocketos/core/pocket_os.cpp $ROOT/src/pocketos/resources/resources.cpp \
$ROOT/src/pocketos/drivers/video.cpp $ROOT/src/pocketos/drivers/register.cpp \
$ROOT/src/pocketos/services/video.cpp $ROOT/src/pocketos/services/theme.cpp $ROOT/src/pocketos/services/register.cpp \
$ROOT/src/apps/pocket_os_apps.cpp $TARGET_DIR/pocket_os_platform_freestanding.cpp \
$TARGET_DIR/runtime.cpp $TARGET_DIR/start.cpp"

echo "PocketOS target: freestanding"
echo "Settings: $TARGET_DIR/pocket_os_settings.h"
rm -rf "$BUILD"
mkdir -p "$BUILD/obj" || fail mkdir "$BUILD"

echo "[1/4] compile freestanding objects"
OBJECTS=""
INDEX=0
for SOURCE in $SOURCES; do
    INDEX=$((INDEX + 1))
    OBJECT="$BUILD/obj/$INDEX.o"
    # shellcheck disable=SC2086
    $CXX $COMMON -c "$SOURCE" -o "$OBJECT" || fail compile "$SOURCE"
    OBJECTS="$OBJECTS $OBJECT"
done

echo "[2/4] link without CRT or host libraries"
# shellcheck disable=SC2086
$CXX -nostdlib -static -Wl,--build-id=none -Wl,--gc-sections -Wl,-T,"$TARGET_DIR/linker.ld" \
    -Wl,-Map,"$BUILD/PocketOS.map" $OBJECTS -o "$BUILD/PocketOS.elf" || fail link PocketOS.elf

echo "[3/4] reject unresolved symbols"
UNDEFINED=$(nm -u "$BUILD/PocketOS.elf" || true)
[ -z "$UNDEFINED" ] || fail symbols "$UNDEFINED"

echo "[4/4] exercise custom runtime helpers"
$CXX -std=c++17 -Wall -Wextra -Werror -pedantic -O0 \
    -I"$ROOT/src" "$ROOT/tests/pocket_os_freestanding_runtime_smoke.cpp" \
    "$TARGET_DIR/runtime.cpp" -o "$BUILD/runtime_smoke" \
    || fail runtime compile
"$BUILD/runtime_smoke" || fail runtime behavior

echo "PocketOS target freestanding: PASS"
echo "Firmware ELF: $BUILD/PocketOS.elf"
