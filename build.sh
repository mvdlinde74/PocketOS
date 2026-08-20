#!/bin/sh
# PocketOS root build pipeline and target dispatcher.
# With no arguments, tests and benchmarks gate the Linux SDL simulator.

set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

if [ "$#" -eq 0 ]; then
    echo "PocketOS [1/3] build, test and cover a-shell_gtest"
    (cd "$ROOT/src/platform/a-shell_gtest" && sh ./build.sh) || exit $?
    echo
    echo "PocketOS [2/3] build and run performance target"
    (cd "$ROOT/src/platform/performance" && sh ./build.sh) || exit $?
    echo
    echo "PocketOS [3/3] build and run Linux SDL (20-app catalogue)"
    cd "$ROOT/src/platform/linux_sdl" || exit 2
    exec sh ./build.sh
fi

TARGET="$1"
shift

case "$TARGET" in
    linux_sdl|linux|sdl|sdl32|desktop)
        TARGET_DIR="src/platform/linux_sdl" ;;
    a-shell_gtest|ashell|test)
        TARGET_DIR="src/platform/a-shell_gtest" ;;
    null)
        TARGET_DIR="src/platform/null" ;;
    ppm|ppm_800x480|screenshot)
        TARGET_DIR="src/platform/ppm_800x480" ;;
    freestanding|bare)
        TARGET_DIR="src/platform/freestanding" ;;
    performance|perf|benchmark)
        TARGET_DIR="src/platform/performance" ;;
    acceptance|accept)
        TARGET_DIR="acceptance" ;;
    waveshare|waveshare_1_8|waveshare_esp32s3_1_8_superamoled)
        TARGET_DIR="src/platform/waveshare_esp32s3_1_8_superamoled" ;;
    *)
        echo "PocketOS: unknown target '$TARGET'"
        echo "Available: sdl32, a-shell_gtest, performance, null, ppm_800x480, freestanding, waveshare, acceptance"
        exit 2 ;;
esac

[ -d "$ROOT/$TARGET_DIR" ] || { echo "PocketOS: missing $TARGET_DIR"; exit 2; }
echo "PocketOS root -> $TARGET_DIR"
cd "$ROOT/$TARGET_DIR" || exit 2
exec sh ./build.sh "$@"
