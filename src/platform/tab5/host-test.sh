#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
cd "$ROOT"
. ./src/sources.sh
python3 src/platform/tab5/deps.py
D="$ROOT/.pio/tab5-deps"
T="$ROOT/src/platform/tab5"
mkdir -p build
"${CXX:-g++}" -std=c++17 -O2 -ffp-contract=off -DDEMO_WEB -DSPECTACLE_TAB5 -DKEHMRA_AA_GRID=3 -DSPECTACLE_POSITION_CACHE \
    -Isrc -I"$T" -Itests/tab5_host_shim -I"$D/raith-ports/targets/tab5/overlay/include" -I"$D" -I"$D/demo/src" -I"$D/demo/web" \
    -I"$D/rasta/include" -I"$D/kehmra/include" -I"$D/tinyxml2" -I"$D/contracts" \
    $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES "$T"/engine_*.cpp tests/tab5_first_light.cpp -o build/tab5-host-test
./build/tab5-host-test
