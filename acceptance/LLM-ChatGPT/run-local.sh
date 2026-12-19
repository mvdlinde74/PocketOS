#!/bin/sh
# Build the versioned local runner and execute the existing three-test suite.
# Only the explicit --self-test mode is used by GitHub (network disabled).
set -eu
case "${1-}" in
  '') mode=live ;;
  --all) mode=all ;;
  --atum) mode=atum ;;
  --with-atum) mode=with-atum ;;
  --self-test) mode=self-test ;;
  *) echo "Usage: sh acceptance/LLM-ChatGPT/run-local.sh [--self-test|--all|--atum|--with-atum]" >&2; exit 2 ;;
esac
[ "$#" -le 1 ] || { echo "Unexpected arguments" >&2; exit 2; }
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$here/../.." && pwd)
if command -v docker >/dev/null 2>&1 && docker info >/dev/null 2>&1; then
  engine=docker
elif command -v podman >/dev/null 2>&1 && podman info >/dev/null 2>&1; then
  engine=podman
else
  echo "BLOCKED — a working local Docker or Podman engine is required." >&2
  exit 2
fi
if [ "$(id -u)" -eq 0 ]; then
  echo "BLOCKED — run as a normal user (rootless Podman or Docker access), not root." >&2
  exit 2
fi
context=$(mktemp -d)
trap 'rm -rf "$context"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
mkdir -p "$context/acceptance/LLM-ChatGPT" "$context/license"
for f in Dockerfile run.cjs oracle.cjs atum-reference.cjs atum-spark.fixture.html atum-spark.fixture.LICENSE oracle.test.cjs container.test.cjs; do
  cp "$here/$f" "$context/acceptance/LLM-ChatGPT/$f"
done
cp "$root/license/crown.svg" "$context/license/crown.svg"
# Deliberately pass a tiny allowlisted build context; never the checkout,
# .git, home directory, tokens, unrelated files or browser profile.
image=pocketos-llm-chatgpt:1.0
if ! "$engine" build --tag "$image" --file "$context/acceptance/LLM-ChatGPT/Dockerfile" "$context"; then
  echo "BLOCKED — cannot build the local Chromium image; check normal registry access." >&2
  exit 2
fi
# Use an immutable image ID for this run, even if another local build changes
# the tag. A local user never needs to install Node or Playwright on the host.
image_id=$("$engine" image inspect --format '{{.Id}}' "$image")
# Podman rootless maps the host UID to the corresponding container UID.
if [ "$engine" = podman ]; then
  set -- --userns=keep-id
else
  set --
fi
if [ "$mode" = self-test ]; then
  "$engine" run --rm --init --network=none --cap-drop=ALL \
    --security-opt=no-new-privileges --shm-size=512m --user "$(id -u):$(id -g)" "$@" \
    --entrypoint node "$image_id" --test acceptance/LLM-ChatGPT/oracle.test.cjs acceptance/LLM-ChatGPT/container.test.cjs
  exit $?
fi
output=$(mktemp -d "${TMPDIR:-/tmp}/pocketos-llm-chatgpt.XXXXXX")
output=$(CDPATH= cd -- "$output" && pwd)
echo "Evidence directory: $output/result"
# The Actions job uploads the real report even when live qualification fails.
if [ -n "${GITHUB_OUTPUT:-}" ]; then printf "evidence=%s/result\n" "$output" >> "$GITHUB_OUTPUT"; fi
status=0
# Preserve default three-case output; the nine-case command shares the oracle.
if [ "$mode" = all ] || [ "$mode" = atum ] || [ "$mode" = with-atum ]; then
  set -- "$@" --mount "type=bind,source=$output,target=/evidence" "$image_id" --output /evidence/result "--$mode"
else
  set -- "$@" --mount "type=bind,source=$output,target=/evidence" "$image_id"
fi
"$engine" run --rm --init --cap-drop=ALL --security-opt=no-new-privileges \
  --shm-size=512m --user "$(id -u):$(id -g)" "$@" || status=$?
if [ -f "$output/result/report.md" ]; then
  cat "$output/result/report.md"
else
  echo "BLOCKED — container ended before producing a qualification report." >&2
  [ "$status" -ne 0 ] || status=2
fi
echo "Evidence directory: $output/result"
exit "$status"
