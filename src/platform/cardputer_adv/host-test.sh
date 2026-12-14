#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
cd "$ROOT"
. ./src/sources.sh
D="$ROOT/.pio/demo-deps"
T="$ROOT/src/platform/cardputer_adv"
mkdir -p build
g++ -std=c++17 -O2 -ffp-contract=off -DDEMO_WEB -DSPECTACLE_CARDPUTER -DKEHMRA_AA_GRID=1 \
    -I"$ROOT/src" -I"$T" -I"$D" -I"$D/demo/src" -I"$D/demo/web" -I"$D/rasta/include" -I"$D/kehmra/include" \
    -I"$D/raith/include" -I"$D/raith-kernel/include" -I"$D/tinyxml2" -I"$D/contracts" \
    $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES "$T"/engine_*.cpp tests/cardputer_spectacle.cpp \
    -o build/cardputer-host-test
./build/cardputer-host-test
