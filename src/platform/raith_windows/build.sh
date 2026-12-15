#!/bin/sh
set -eu
TARGET=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$TARGET/../../.." && pwd)
cd "$ROOT"
MODE=${1:-run}
case "$MODE" in
    build) exec pio run -e raith_windows ;;
    run) exec pio run -e raith_windows -t pocketos_run ;;
    test) pio run -e raith_windows
          exec python tests/hosted_windows_acceptance.py .pio/build/raith_windows/program.exe ;;
    *) echo "Use run, build or test" >&2; exit 1 ;;
esac
