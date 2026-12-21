#!/bin/sh
set -eu
MODE=${1:-spark}
if [ "$MODE" = interactive ]; then
    exec sh "$(dirname "$0")/interactive/build.sh"
fi
if [ "$MODE" = web ]; then
    exec sh "$(dirname "$0")/web/build.sh"
fi
case "$MODE" in spark|flame|burner|burner-test) ;; *) echo 'Usage: build.sh [spark|flame|burner|burner-test|web|interactive]' >&2; exit 1 ;; esac
TARGET=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET/../../.." && pwd)
cd "$ROOT"
[ "$(uname -s):$(uname -m)" = Linux:x86_64 ] || { echo 'ATUM target requires Linux x86_64'; exit 1; }
CXX=${CXX:-clang++}
BUILD="$TARGET/build"
mkdir -p "$BUILD"
REF=235cc76ee0e51faa3487a875a4f2c26d9e31c93a
ATUM=${ATUM_DIR:-"$BUILD/atum-$REF"}
if [ ! -d "$ATUM" ]; then
    git clone --no-checkout https://github.com/vincentteuben/atum.git "$ATUM"
    git -C "$ATUM" checkout --detach "$REF"
fi
ATUM=$(CDPATH= cd -- "$ATUM" && pwd)
# Verify the exact upstream loader sources, including when using ATUM_DIR.
check() { [ "$(git hash-object "$ATUM/$1")" = "$2" ] || { echo "ATUM source mismatch: $1"; exit 1; }; }
check include/Bootloader.h 91c3b19f5edd2b526474075e456e022a59f08fbf
check include/target/posix/bootloader.h 26b9792929e4d683850be0fe7bc8ba1e357da617
check src/target/posix/bootloader.cpp 0fb7be66f5a00bcddf1b465e251ceb2071d71b77
check include/native_image.h 4d92a28513837f22ce83bfd10d8e55b725519718
ROOT=.
. ./src/sources.sh
if [ "$MODE" = burner ] || [ "$MODE" = burner-test ]; then
    RUN="$BUILD/burner"
    mkdir -p "$RUN"
    "$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL \
        -Isrc -I"$TARGET/burner" -I"$ATUM/include" $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES \
        src/platform/linux_sdl/platform_sdl.cpp "$TARGET/burner/burner.cpp" \
        "$ATUM/src/target/posix/bootloader.cpp" -ldl -o "$RUN/PocketOS-BURNER"
    cd "$RUN"
    if [ "$MODE" = burner-test ]; then
        exec python3 "$TARGET/burner/test.py" "$RUN/PocketOS-BURNER"
    fi
    if [ ! -e burner-storage.bin ]; then ./PocketOS-BURNER --install; fi
    exec ./PocketOS-BURNER
fi
rm -f "$BUILD/screenshot.ppm" "$BUILD/frame.rgb565" "$BUILD/storage.bin"
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -DATUM_BURNER_NULL \
    -Isrc -I"$TARGET" -I"$ATUM/include" $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES \
    "$TARGET/spark.cpp" "$ATUM/src/target/posix/bootloader.cpp" -o "$BUILD/PocketOS-ATUM"
cd "$BUILD"
# x86-64 SysV: jmp *(%rdi), where RDI points to Context.entry.
# BOOT v4, machine 1, entry offset 0, CRC32 of header and payload.
python3 - <<'PY'
import struct, zlib
payload = bytes.fromhex('ff 27')
with open('kernel.img', 'wb') as f:
    prefix = struct.pack('<4sHHII', b'BOOT', 4, 1, len(payload), 0)
    f.write(prefix + struct.pack('<I', zlib.crc32(payload, zlib.crc32(prefix))))
    f.write(payload)
PY
./PocketOS-ATUM
[ "$(wc -c < frame.rgb565)" -eq 768000 ]
# Reviewed independent historical Linux-filter hero; see README provenance.
printf '%s  %s\n' 47d03472fab6bdaea7d6c823a40c00444ff34f82424a711bc3c3c3e4f3c75bc7 frame.rgb565 1440e9e2750fa03745dd296fc6bdc37d9dbdaa72132064f563c1820a06ecfc02 screenshot.ppm | sha256sum -c -
echo 'Golden image: PASS'
if [ "$MODE" = flame ]; then
    python3 "$TARGET/flame.py" "$BUILD/PocketOS-ATUM" "$BUILD/storage.bin"
fi
