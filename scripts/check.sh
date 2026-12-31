#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for t in test gate_test tx_test digi_test telemetry_test; do
    gcc -std=c11 -Wall -Werror "$t.c" -lm -o "$tmp/$t"
    "$tmp/$t"
done
