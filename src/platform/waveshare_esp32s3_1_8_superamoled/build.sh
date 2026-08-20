#!/bin/sh
# PlatformIO wrapper for the Waveshare ESP32-S3 1.8" Super AMOLED target.
# Examples:
#   sh build.sh
#   sh build.sh -t upload -t monitor
# You can also invoke `pio run ...` directly in this directory.

command -v pio >/dev/null 2>&1 || {
    echo "ERROR: pio not found"
    exit 1
}

echo "PocketOS target: waveshare_esp32s3_1_8_superamoled"
echo "Settings: $(pwd)/pocket_os_settings.h"
exec pio run "$@"
