#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
cd "$ROOT"
. ./src/sources.sh
mkdir -p build
"${CXX:-g++}" -std=c++17 -O2 -Isrc -Isrc/platform/tab5 \
    $POCKETOS_ALL_SOURCES $POCKETOS_APP_SOURCES tests/tab5_first_light.cpp -o build/tab5-host-test
./build/tab5-host-test
