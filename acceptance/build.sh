#!/bin/sh
set -eu
cd "$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
ROOT=.
. ./src/sources.sh
CXX=${CXX:-clang++}
MODE=${1:-normal}
FLAGS=
case "$MODE" in
 normal) ;;
 sanitize|--sanitize) MODE=sanitize; FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"; export UBSAN_OPTIONS=halt_on_error=1 ;;
 *) echo "usage: $0 [normal|sanitize]" >&2; exit 2 ;;
esac
BUILD="build/acceptance/$MODE"
mkdir -p "$BUILD"
"$CXX" -std=c++17 -O0 -g -Wall -Wextra -Werror -pedantic $FLAGS \
 -Isrc -Isrc/platform/linux_sdl $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES \
 src/platform/linux_sdl/platform_sdl.cpp acceptance/display_acceptance.cpp -ldl -o "$BUILD/display"
"$BUILD/display" "$BUILD"
"$CXX" -std=c++17 -O0 -g -Wall -Wextra -Werror -pedantic $FLAGS \
 -Isrc -Iacceptance/serial_only $POCKETOS_CORE_SOURCES $POCKETOS_RESOURCE_SOURCES \
 $POCKETOS_RUNTIME_SOURCES src/drivers/serial.cpp src/drivers/register.cpp \
 src/services/logging.cpp src/services/register.cpp $POCKETOS_APP_SOURCES \
 acceptance/serial_acceptance.cpp -o "$BUILD/serial"
"$BUILD/serial"
