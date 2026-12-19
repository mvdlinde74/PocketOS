#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT"
case "${1:-}" in
    '') ;;
    clean) rm -rf build/fast ;;
    *) echo "usage: $0 [clean]" >&2; exit 2 ;;
esac
ROOT=.
. ./src/sources.sh
CXX=${CXX:-c++}
JOBS=${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)}
# Cap default parallelism on unusually large or memory-constrained CI hosts.
if [ "$JOBS" -gt 12 ]; then JOBS=12; fi
mkdir -p build/fast
# Invalidate objects and relink when compiler, manifest or build rules change.
{
    printf '%s\n' "$CXX" "$(command -v "$CXX")" "$("$CXX" --version)" "$POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES"
    cat tests/fast/Makefile tests/fast/build.sh src/sources.sh
} > build/fast/configuration.new
if ! cmp -s build/fast/configuration.new build/fast/configuration; then
    mv build/fast/configuration.new build/fast/configuration
else
    rm build/fast/configuration.new
fi
make -j"$JOBS" -f tests/fast/Makefile CXX="$CXX" \
    SOURCES="$POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES tests/foundation/unit.cpp"
build/fast/unit
build/fast/time_display
