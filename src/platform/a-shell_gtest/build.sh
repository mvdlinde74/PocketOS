#!/bin/sh
# A-Shell/WASI PocketOS target.
# This is the default repository build target and owns the full test pipeline.

set -u

TARGET_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET_DIR/../../.." && pwd)
CXX="${CXX:-clang++}"
BUILD="$TARGET_DIR/build"
COMMON="-std=c++17 -Wall -Wextra -Werror -Wno-unused-command-line-argument -pedantic -O0 -g -I$ROOT/src -I$ROOT/tests -I$TARGET_DIR"
COV="-fprofile-instr-generate -fcoverage-mapping"
BUILD_ID="2026-08-20-TARGETS-ASHELL-V2"

fail(){ echo; echo "ERROR [$1]: $2"; exit 1; }
command -v "$CXX" >/dev/null 2>&1 || fail preflight "$CXX not found"

echo "PocketOS target: a-shell_gtest"
echo "Build ID: $BUILD_ID"
echo "Compiler: $CXX"
TARGET_TRIPLE=$($CXX -dumpmachine 2>/dev/null || echo unknown)
echo "Compiler target: $TARGET_TRIPLE"
echo "Settings: $TARGET_DIR/pocket_os_settings.h"
echo

RELOC_EXTRA=""
case "$TARGET_TRIPLE" in *linux*|*darwin*) RELOC_EXTRA="-no-pie";; esac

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
$ROOT/src/pocketos/resources/resources.cpp \
$ROOT/src/pocketos/drivers/video.cpp \
$ROOT/src/pocketos/drivers/audio.cpp \
$ROOT/src/pocketos/drivers/input.cpp \
$ROOT/src/pocketos/drivers/sensors.cpp \
$ROOT/src/pocketos/drivers/storage.cpp \
$ROOT/src/pocketos/drivers/network.cpp \
$ROOT/src/pocketos/drivers/serial.cpp \
$ROOT/src/pocketos/drivers/register.cpp \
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
APP_SRC="$ROOT/src/apps/pocket_os_apps.cpp"
PLATFORM_SRC="$TARGET_DIR/pocket_os_platform_gtest.cpp"
NULL_SRC="$ROOT/src/platform/null/pocket_os_platform_null.cpp"

rm -rf "$BUILD" || fail clean "cannot remove build directory"
mkdir -p "$BUILD/obj/core" "$BUILD/obj/apps" "$BUILD/obj/platform" || fail mkdir "cannot create build directory"

echo "[1/6] compile libraries"
CORE_OBJECTS=""; index=0
for src in $CORE_SOURCES; do
    index=$((index+1)); obj="$BUILD/obj/core/core_$index.o"
    echo "  core[$index] $(basename "$src")"
    # shellcheck disable=SC2086
    $CXX $COMMON -c "$src" -o "$obj" || fail compile "$src"
    CORE_OBJECTS="$CORE_OBJECTS $obj"
done
# shellcheck disable=SC2086
$CXX $COMMON -c "$APP_SRC" -o "$BUILD/obj/apps/apps.o" || fail compile "$APP_SRC"
# shellcheck disable=SC2086
$CXX $COMMON -DPOCKET_OS_PLATFORM_GTEST -c "$PLATFORM_SRC" -o "$BUILD/obj/platform/platform.o" || fail compile "$PLATFORM_SRC"

# Pure relocatable libraries: no CRT and therefore no accidental _start.
# shellcheck disable=SC2086
$CXX -nostdlib $RELOC_EXTRA -Wl,-r $CORE_OBJECTS -o "$BUILD/pocket_os.o" || fail library pocket_os.o
cp "$BUILD/obj/apps/apps.o" "$BUILD/pocket_os_apps.o" || fail library pocket_os_apps.o
cp "$BUILD/obj/platform/platform.o" "$BUILD/pocket_os_platform.o" || fail library pocket_os_platform.o

echo "[2/6] unit tests"
# shellcheck disable=SC2086
$CXX $COMMON -DPOCKET_OS_PLATFORM_GTEST -DPOCKET_OS_SOURCE_ROOT=\"$ROOT\" \
    "$ROOT/tests/pocket_os_all_test.cpp" \
    "$BUILD/pocket_os.o" "$BUILD/pocket_os_apps.o" "$BUILD/pocket_os_platform.o" \
    -o "$BUILD/pocket_os_tests" || fail link-tests tests
"$BUILD/pocket_os_tests" || fail tests "unit tests failed"

echo "[3/6] NULL target cross-check"
# Compile the NULL backend using NULL's own settings, not this target's.
NULL_SETTINGS="$ROOT/src/platform/null"
NULL_COMMON="-std=c++17 -Wall -Wextra -Werror -Wno-unused-command-line-argument -pedantic -O0 -g -I$ROOT/src -I$ROOT/tests -I$NULL_SETTINGS"
NULL_CORE_OBJECTS=""; index=0
mkdir -p "$BUILD/obj/nullcore"
for src in $CORE_SOURCES; do
    index=$((index+1)); obj="$BUILD/obj/nullcore/core_$index.o"
    # shellcheck disable=SC2086
    $CXX $NULL_COMMON -c "$src" -o "$obj" || fail null-compile "$src"
    NULL_CORE_OBJECTS="$NULL_CORE_OBJECTS $obj"
done
# shellcheck disable=SC2086
$CXX $NULL_COMMON -c "$APP_SRC" -o "$BUILD/obj/apps/null_apps.o" || fail null-compile "$APP_SRC"
# shellcheck disable=SC2086
$CXX $NULL_COMMON -c "$NULL_SRC" -o "$BUILD/obj/platform/null.o" || fail null-compile "$NULL_SRC"
# shellcheck disable=SC2086
$CXX -nostdlib $RELOC_EXTRA -Wl,-r $NULL_CORE_OBJECTS -o "$BUILD/null_pocket_os.o" || fail null-library pocket_os.o
# shellcheck disable=SC2086
$CXX $NULL_COMMON "$ROOT/tests/pocket_os_null_test.cpp" "$BUILD/null_pocket_os.o" "$BUILD/obj/apps/null_apps.o" "$BUILD/obj/platform/null.o" -o "$BUILD/null_smoke" || fail null-link smoke
"$BUILD/null_smoke" || fail null-smoke run
echo "NULL target: PASS"

echo "[4/6] target settings matrix"
for SETTINGS in "$ROOT"/src/platform/*/pocket_os_settings.h; do
    SETTINGS_DIR=$(dirname "$SETTINGS")
    SETTINGS_NAME=$(basename "$SETTINGS_DIR")
    printf '  %-42s' "$SETTINGS_NAME"
    $CXX -std=c++17 -Wall -Wextra -Werror -pedantic -fsyntax-only \
        -I"$ROOT/src" -I"$SETTINGS_DIR" \
        "$ROOT/tests/pocket_os_settings_contract.cpp" \
        || fail settings "$SETTINGS_NAME"
    echo "PASS"
done

INVALID_SETTINGS="$ROOT/tests/settings/invalid_air"
if $CXX -std=c++17 -fsyntax-only -I"$ROOT/src" -I"$INVALID_SETTINGS" \
    "$ROOT/tests/pocket_os_settings_contract.cpp" >/dev/null 2>&1; then
    fail settings "invalid AIR configuration was accepted"
fi
echo "  invalid_air dependency rejection          PASS"

echo "[5/6] coverage"
PROFDATA=$(command -v llvm-profdata 2>/dev/null || true)
LLVMCOV=$(command -v llvm-cov 2>/dev/null || true)
if [ -n "$PROFDATA" ] && [ -n "$LLVMCOV" ]; then
    # shellcheck disable=SC2086
    $CXX $COMMON -DPOCKET_OS_PLATFORM_GTEST -DPOCKET_OS_SOURCE_ROOT=\"$ROOT\" \
        $COV "$ROOT/tests/pocket_os_all_test.cpp" $CORE_SOURCES "$APP_SRC" \
        "$PLATFORM_SRC" -o "$BUILD/coverage" || fail coverage-compile suite
    LLVM_PROFILE_FILE="$BUILD/pocket_os.profraw" "$BUILD/coverage" >/dev/null || fail coverage-run suite
    "$PROFDATA" merge -sparse "$BUILD/pocket_os.profraw" -o "$BUILD/pocket_os.profdata" || fail coverage profdata
    "$LLVMCOV" report "$BUILD/coverage" -instr-profile="$BUILD/pocket_os.profdata" \
        "$ROOT/src/pocketos/core/pocket_os.cpp" \
        "$ROOT/src/pocketos/core/animation.cpp" \
        "$ROOT/src/pocketos/core/boot.cpp" \
        "$ROOT/src/pocketos/core/graphics.cpp" \
        "$ROOT/src/pocketos/core/performance.cpp" \
        "$ROOT/src/pocketos/core/gui.cpp" \
        "$ROOT/src/pocketos/core/gui_objects.cpp" \
        "$ROOT/src/pocketos/core/registry.cpp" \
        "$ROOT/src/pocketos/core/shell.cpp"
else
    GCOV_CXX=$(command -v g++ 2>/dev/null || true)
    GCOV_TOOL=$(command -v gcov 2>/dev/null || true)
    if [ -n "$GCOV_CXX" ] && [ -n "$GCOV_TOOL" ]; then
        GCOV_BUILD="$BUILD/gcov"
        # GCC diagnoses legacy compact statements as misleading indentation;
        # Clang remains the warning-as-error compiler for the mandatory build.
        GCOV_COMMON="-std=c++17 -Wall -Wextra -Wno-misleading-indentation -pedantic -O0 -g --coverage -I$ROOT/src -I$ROOT/tests -I$TARGET_DIR"
        mkdir -p "$GCOV_BUILD/obj" "$GCOV_BUILD/report" \
            || fail coverage-mkdir "$GCOV_BUILD"
        GCOV_OBJECTS=""
        index=0
        for src in $CORE_SOURCES; do
            index=$((index+1)); obj="$GCOV_BUILD/obj/core_$index.o"
            # shellcheck disable=SC2086
            $GCOV_CXX $GCOV_COMMON -c "$src" -o "$obj" \
                || fail coverage-compile "$src"
            GCOV_OBJECTS="$GCOV_OBJECTS $obj"
        done
        # shellcheck disable=SC2086
        $GCOV_CXX $GCOV_COMMON -c "$APP_SRC" -o "$GCOV_BUILD/obj/apps.o" \
            || fail coverage-compile "$APP_SRC"
        # shellcheck disable=SC2086
        $GCOV_CXX $GCOV_COMMON -DPOCKET_OS_PLATFORM_GTEST -c "$PLATFORM_SRC" \
            -o "$GCOV_BUILD/obj/platform.o" \
            || fail coverage-compile "$PLATFORM_SRC"
        # shellcheck disable=SC2086
        $GCOV_CXX $GCOV_COMMON -DPOCKET_OS_PLATFORM_GTEST \
            -DPOCKET_OS_SOURCE_ROOT=\"$ROOT\" \
            -c "$ROOT/tests/pocket_os_all_test.cpp" \
            -o "$GCOV_BUILD/obj/tests.o" \
            || fail coverage-compile tests
        # shellcheck disable=SC2086
        $GCOV_CXX --coverage $GCOV_OBJECTS "$GCOV_BUILD/obj/apps.o" \
            "$GCOV_BUILD/obj/platform.o" "$GCOV_BUILD/obj/tests.o" \
            -o "$GCOV_BUILD/coverage" || fail coverage-link suite
        "$GCOV_BUILD/coverage" >/dev/null || fail coverage-run suite
        echo "Coverage engine: gcov"
        (
            cd "$GCOV_BUILD/report" || exit 1
            for index in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do
                "$GCOV_TOOL" -b -c "../obj/core_$index.gcno" || exit 1
            done
        ) || fail coverage-report gcov
    else
        echo "Coverage: unavailable (install LLVM coverage tools or GCC/gcov)"
    fi
fi

echo "[6/6] done"
echo "PocketOS target a-shell_gtest: PASS"
echo "Libraries:"
echo "  $BUILD/pocket_os.o"
echo "  $BUILD/pocket_os_platform.o"
echo "  $BUILD/pocket_os_apps.o"
