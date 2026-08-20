#!/bin/sh
# PocketOS root target dispatcher.
# Default on the Ubuntu development workstation: linux_sdl.

set -u
TARGET="${1:-linux_sdl}"
if [ "$#" -gt 0 ]; then shift; fi

case "$TARGET" in
    linux_sdl|linux|sdl|desktop)
        TARGET_DIR="src/platform/linux_sdl" ;;
    a-shell_gtest|ashell|test)
        TARGET_DIR="src/platform/a-shell_gtest" ;;
    null)
        TARGET_DIR="src/platform/null" ;;
    waveshare|waveshare_1_8|waveshare_esp32s3_1_8_superamoled)
        TARGET_DIR="src/platform/waveshare_esp32s3_1_8_superamoled" ;;
    *)
        echo "PocketOS: unknown target '$TARGET'"
        echo "Available: linux_sdl (default), a-shell_gtest, null, waveshare"
        exit 2 ;;
esac

[ -d "$TARGET_DIR" ] || { echo "PocketOS: missing $TARGET_DIR"; exit 2; }
echo "PocketOS root -> $TARGET_DIR"
cd "$TARGET_DIR" || exit 2
exec sh ./build.sh "$@"
