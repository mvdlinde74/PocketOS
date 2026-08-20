#!/bin/sh
# Compile and run PocketOS end-to-end platform acceptance profiles.

set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/.." && pwd)
BUILD="$HERE/build"
CXX="${CXX:-clang++}"
COMMON="-std=c++17 -Wall -Wextra -Werror -pedantic -O0 -g -I$ROOT/src"

fail() { echo "ERROR [acceptance]: $1"; exit 1; }
command -v "$CXX" >/dev/null 2>&1 || fail "$CXX not found"
rm -rf "$BUILD" || fail "cannot clean build directory"
mkdir -p "$BUILD" || fail "cannot create build directory"

CORE_SOURCES="\
$ROOT/src/pocketos/core/registry.cpp \
$ROOT/src/pocketos/core/graphics.cpp \
$ROOT/src/pocketos/core/performance.cpp \
$ROOT/src/pocketos/core/logging.cpp \
$ROOT/src/pocketos/core/contexts.cpp \
$ROOT/src/pocketos/core/context.cpp \
$ROOT/src/pocketos/core/animation.cpp \
$ROOT/src/pocketos/core/boot.cpp \
$ROOT/src/pocketos/core/gui.cpp \
$ROOT/src/pocketos/core/gui_objects.cpp \
$ROOT/src/pocketos/core/shell.cpp \
$ROOT/src/pocketos/core/repl.cpp \
$ROOT/src/pocketos/core/bridge.cpp \
$ROOT/src/pocketos/core/pocket_os.cpp \
$ROOT/src/pocketos/resources/resources.cpp"

DRIVER_SOURCES="\
$ROOT/src/pocketos/drivers/video.cpp \
$ROOT/src/pocketos/drivers/audio.cpp \
$ROOT/src/pocketos/drivers/input.cpp \
$ROOT/src/pocketos/drivers/sensors.cpp \
$ROOT/src/pocketos/drivers/storage.cpp \
$ROOT/src/pocketos/drivers/network.cpp \
$ROOT/src/pocketos/drivers/serial.cpp \
$ROOT/src/pocketos/drivers/register.cpp"

SERVICE_SOURCES="\
$ROOT/src/pocketos/services/video.cpp \
$ROOT/src/pocketos/services/datetime.cpp \
$ROOT/src/pocketos/services/orientation.cpp \
$ROOT/src/pocketos/services/power.cpp \
$ROOT/src/pocketos/services/storage.cpp \
$ROOT/src/pocketos/services/network.cpp \
$ROOT/src/pocketos/services/audio.cpp \
$ROOT/src/pocketos/services/theme.cpp \
$ROOT/src/pocketos/services/logging.cpp \
$ROOT/src/pocketos/services/input.cpp \
$ROOT/src/pocketos/services/register.cpp"

echo "[1/3] compile full display acceptance image"
# shellcheck disable=SC2086
$CXX $COMMON -I"$HERE/full" -DPOCKET_OS_SOURCE_ROOT=\"$ROOT\" \
    -DPOCKET_OS_ACCEPTANCE_BUILD=\"$BUILD\" $CORE_SOURCES $DRIVER_SOURCES \
    $SERVICE_SOURCES "$ROOT/src/apps/pocket_os_apps.cpp" \
    "$HERE/display_acceptance.cpp" -o "$BUILD/display_acceptance" \
    || fail "display image did not compile"

echo "[2/3] run native display profiles"
for PROFILE in \
    mono_128x64_2btn \
    epaper_250x122_4btn \
    rgb565_448x368_2btn \
    rgb565_800x480_8btn \
    rgb888_1280x800_32btn; do
    "$BUILD/display_acceptance" "$PROFILE" || fail "$PROFILE"
done

echo "[3/3] compile and run serial-only image"
# shellcheck disable=SC2086
$CXX $COMMON -I"$HERE/serial_only" -DPOCKET_OS_SOURCE_ROOT=\"$ROOT\" \
    $CORE_SOURCES \
    "$ROOT/src/pocketos/drivers/serial.cpp" \
    "$ROOT/src/pocketos/drivers/register.cpp" \
    "$ROOT/src/pocketos/services/logging.cpp" \
    "$ROOT/src/pocketos/services/register.cpp" \
    "$ROOT/src/apps/pocket_os_apps.cpp" \
    "$HERE/serial_acceptance.cpp" -o "$BUILD/serial_acceptance" \
    || fail "serial-only image did not compile"
"$BUILD/serial_acceptance" || fail "serial-only profile"

echo "PocketOS acceptance: PASS"
