#!/bin/sh
# Deterministic, dependency-free 800x480 screenshot and golden-image target.

set -u

TARGET_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET_DIR/../../.." && pwd)
CXX="${CXX:-clang++}"
BUILD="$TARGET_DIR/build"
COMMON="-std=c++17 -Wall -Wextra -Werror -pedantic -O2 -I$ROOT/src -I$TARGET_DIR"

fail(){ echo; echo "ERROR [$1]: $2"; exit 1; }
command -v "$CXX" >/dev/null 2>&1 || fail preflight "$CXX not found"
command -v sha256sum >/dev/null 2>&1 || fail preflight "sha256sum not found"

SOURCES="\
$ROOT/src/pocketos/core/registry.cpp $ROOT/src/pocketos/core/graphics.cpp $ROOT/src/pocketos/core/logging.cpp \
$ROOT/src/pocketos/core/contexts.cpp $ROOT/src/pocketos/core/context.cpp $ROOT/src/pocketos/core/animation.cpp $ROOT/src/pocketos/core/boot.cpp \
$ROOT/src/pocketos/core/gui.cpp $ROOT/src/pocketos/core/gui_objects.cpp $ROOT/src/pocketos/core/shell.cpp $ROOT/src/pocketos/core/repl.cpp \
$ROOT/src/pocketos/core/bridge.cpp $ROOT/src/pocketos/core/pocket_os.cpp $ROOT/src/pocketos/resources/resources.cpp \
$ROOT/src/pocketos/drivers/video.cpp $ROOT/src/pocketos/drivers/audio.cpp $ROOT/src/pocketos/drivers/input.cpp \
$ROOT/src/pocketos/drivers/sensors.cpp $ROOT/src/pocketos/drivers/storage.cpp $ROOT/src/pocketos/drivers/network.cpp \
$ROOT/src/pocketos/drivers/serial.cpp $ROOT/src/pocketos/drivers/register.cpp \
$ROOT/src/pocketos/services/video.cpp $ROOT/src/pocketos/services/datetime.cpp $ROOT/src/pocketos/services/orientation.cpp \
$ROOT/src/pocketos/services/power.cpp $ROOT/src/pocketos/services/storage.cpp $ROOT/src/pocketos/services/network.cpp \
$ROOT/src/pocketos/services/audio.cpp $ROOT/src/pocketos/services/theme.cpp $ROOT/src/pocketos/services/logging.cpp \
$ROOT/src/pocketos/services/input.cpp $ROOT/src/pocketos/services/register.cpp $ROOT/src/apps/pocket_os_apps.cpp \
$TARGET_DIR/pocket_os_platform_ppm.cpp $ROOT/src/main.cpp"

echo "PocketOS target: ppm_800x480"
echo "Settings: $TARGET_DIR/pocket_os_settings.h"
rm -rf "$BUILD"
mkdir -p "$BUILD" || fail mkdir "$BUILD"

echo "[1/3] compile and link"
# shellcheck disable=SC2086
$CXX $COMMON $SOURCES -o "$BUILD/PocketOS-PPM" || fail compile PocketOS-PPM

echo "[2/3] render 800x480 framebuffer"
(cd "$TARGET_DIR" && "$BUILD/PocketOS-PPM") || fail render screenshot.ppm
[ -s "$BUILD/screenshot.ppm" ] || fail render "screenshot.ppm is empty"

echo "[3/3] compare golden SHA-256"
EXPECTED=$(tr -d '[:space:]' < "$TARGET_DIR/golden.sha256")
ACTUAL=$(sha256sum "$BUILD/screenshot.ppm" | awk '{print $1}')
[ "$ACTUAL" = "$EXPECTED" ] || fail golden "expected $EXPECTED, got $ACTUAL"

echo "PocketOS target ppm_800x480: PASS"
echo "Screenshot: $BUILD/screenshot.ppm"
