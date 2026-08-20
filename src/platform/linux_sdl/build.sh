#!/bin/sh
# PocketOS Linux SDL target.
#
# Usage:
#   sh build.sh            build and launch
#   sh build.sh --no-run   build only
#
# SDL2 is loaded dynamically by platform_sdl.cpp; development headers are not
# required.  Ubuntu package needed at runtime: libsdl2-2.0-0.

set -u

TARGET_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET_DIR/../../.." && pwd)
CXX="${CXX:-clang++}"
BUILD="$TARGET_DIR/build"
COMMON="-std=c++17 -Wall -Wextra -Werror -pedantic -O2 -g -I$ROOT/src -I$TARGET_DIR"
RELOC="-nostdlib -no-pie -Wl,-r"
RUN=1
[ "${1:-}" = "--no-run" ] && RUN=0

fail(){ echo; echo "ERROR [$1]: $2"; exit 1; }
command -v "$CXX" >/dev/null 2>&1 || fail preflight "$CXX not found"

CORE_SOURCES="\
$ROOT/src/pocketos/core/registry.cpp $ROOT/src/pocketos/core/graphics.cpp $ROOT/src/pocketos/core/logging.cpp \
$ROOT/src/pocketos/core/contexts.cpp $ROOT/src/pocketos/core/context.cpp $ROOT/src/pocketos/core/animation.cpp $ROOT/src/pocketos/core/boot.cpp \
$ROOT/src/pocketos/core/gui.cpp $ROOT/src/pocketos/core/gui_objects.cpp \
$ROOT/src/pocketos/core/shell.cpp $ROOT/src/pocketos/core/bridge.cpp $ROOT/src/pocketos/core/pocket_os.cpp \
$ROOT/src/pocketos/resources/resources.cpp \
$ROOT/src/pocketos/drivers/video.cpp $ROOT/src/pocketos/drivers/audio.cpp $ROOT/src/pocketos/drivers/input.cpp \
$ROOT/src/pocketos/drivers/sensors.cpp $ROOT/src/pocketos/drivers/storage.cpp $ROOT/src/pocketos/drivers/network.cpp \
$ROOT/src/pocketos/drivers/serial.cpp $ROOT/src/pocketos/drivers/register.cpp \
$ROOT/src/pocketos/services/video.cpp $ROOT/src/pocketos/services/datetime.cpp $ROOT/src/pocketos/services/orientation.cpp $ROOT/src/pocketos/services/power.cpp \
$ROOT/src/pocketos/services/storage.cpp $ROOT/src/pocketos/services/network.cpp $ROOT/src/pocketos/services/audio.cpp \
$ROOT/src/pocketos/services/theme.cpp $ROOT/src/pocketos/services/logging.cpp $ROOT/src/pocketos/services/register.cpp"

APP_SRC="$ROOT/src/apps/pocket_os_apps.cpp"
PLATFORM_SRC="$TARGET_DIR/platform_sdl.cpp"
MAIN_SRC="$ROOT/src/main.cpp"

printf '%s\n' "PocketOS target: linux_sdl" \
              "Display: 368x448 RGB565" \
              "Compiler: $CXX" \
              "Settings: $TARGET_DIR/pocket_os_settings.h" \
              ""

rm -rf "$BUILD"
mkdir -p "$BUILD/obj/core" "$BUILD/obj/apps" "$BUILD/obj/platform" "$BUILD/obj/main" || fail mkdir build

printf '%s\n' "[1/4] compile PocketOS"
CORE_OBJECTS=""; i=0
for src in $CORE_SOURCES; do
    i=$((i+1)); obj="$BUILD/obj/core/$i.o"
    echo "  core[$i] $(basename "$src")"
    # shellcheck disable=SC2086
    $CXX $COMMON -c "$src" -o "$obj" || fail compile "$src"
    CORE_OBJECTS="$CORE_OBJECTS $obj"
done
# shellcheck disable=SC2086
$CXX $COMMON -c "$APP_SRC" -o "$BUILD/obj/apps/apps.o" || fail compile apps
# shellcheck disable=SC2086
$CXX $COMMON -c "$PLATFORM_SRC" -o "$BUILD/obj/platform/platform.o" || fail compile platform_sdl.cpp
# shellcheck disable=SC2086
$CXX $COMMON -c "$MAIN_SRC" -o "$BUILD/obj/main/main.o" || fail compile main.cpp

printf '%s\n' "[2/4] build libraries"
# shellcheck disable=SC2086
$CXX $RELOC $CORE_OBJECTS -o "$BUILD/pocket_os.o" || fail library pocket_os.o
cp "$BUILD/obj/apps/apps.o" "$BUILD/pocket_os_apps.o" || fail library apps
cp "$BUILD/obj/platform/platform.o" "$BUILD/pocket_os_platform.o" || fail library platform

printf '%s\n' "[3/4] link desktop executable"
$CXX "$BUILD/obj/main/main.o" "$BUILD/pocket_os.o" "$BUILD/pocket_os_apps.o" "$BUILD/pocket_os_platform.o" \
    -ldl -o "$BUILD/PocketOS" || fail link PocketOS

echo "PocketOS Linux SDL build: PASS"
echo "Executable: $BUILD/PocketOS"
echo

if [ "$RUN" -eq 1 ]; then
    echo "[4/4] launching PocketOS..."
    echo "Close the SDL window or press ESC/Q to stop PocketOS."
    echo

    LOG_FILE="$BUILD/PocketOS.log"
    : > "$LOG_FILE" || fail launch "cannot create $LOG_FILE"
    "$BUILD/PocketOS" > "$LOG_FILE" 2>&1 &
    POCKETOS_PID=$!
    CONSOLE_PID=""

    cleanup(){
        kill "$POCKETOS_PID" 2>/dev/null || true
        if [ -n "$CONSOLE_PID" ]; then
            kill "$CONSOLE_PID" 2>/dev/null || true
        fi
    }
    trap cleanup HUP INT TERM

    if [ -n "${DISPLAY:-}" ] && command -v zenity >/dev/null 2>&1; then
        echo "Opening the PocketOS Console log window."
        sh "$TARGET_DIR/console_follow.sh" "$LOG_FILE" "$POCKETOS_PID" | \
            zenity --text-info --auto-scroll --title="PocketOS Console" \
                --width=720 --height=520 --font="Monospace 10" \
                >/dev/null 2>&1 &
        CONSOLE_PID=$!
    elif [ -n "${DISPLAY:-}" ] && command -v x-terminal-emulator >/dev/null 2>&1; then
        echo "Opening a PocketOS Console terminal viewer."
        x-terminal-emulator --title="PocketOS Console" -- \
            sh "$TARGET_DIR/console_follow.sh" "$LOG_FILE" "$POCKETOS_PID" \
            >/dev/null 2>&1 &
        CONSOLE_PID=$!
    else
        echo "Desktop terminal unavailable; using the build console only."
    fi
    echo "Log: $LOG_FILE"
    echo

    # Keep logs visible in task/integrated terminals even when the desktop
    # terminal backend is missing or cannot connect to its D-Bus service.
    tail --pid="$POCKETOS_PID" -n +1 -F "$LOG_FILE" || true
    wait "$POCKETOS_PID"
    STATUS=$?
    if [ -n "$CONSOLE_PID" ]; then
        kill "$CONSOLE_PID" 2>/dev/null || true
        wait "$CONSOLE_PID" 2>/dev/null || true
    fi
    trap - HUP INT TERM
    exit "$STATUS"
else
    echo "[4/4] launch skipped (--no-run)"
fi
