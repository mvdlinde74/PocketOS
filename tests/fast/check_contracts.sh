#!/bin/sh
set -eu
cd "$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
# Network-free verification of the preserved offline snapshots.
command -v git >/dev/null || { echo 'FAST: git is required to verify contract snapshots' >&2; exit 1; }
while read -r hash path; do
    case "$hash" in ''|\#*) continue ;; esac
    actual=$(git hash-object --no-filters "$path")
    if [ "$actual" != "$hash" ]; then
        printf 'FAST: pinned contract differs: %s (%s != %s)\n' "$path" "$actual" "$hash" >&2
        exit 1
    fi
done <tests/fast/contracts.lock
echo 'FAST contract snapshots: PASS'
