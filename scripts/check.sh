#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for t in test gate_test tx_test digi_test telemetry_test bulletin_test link_test serial_test gps_test rgb_test qth_test; do
    gcc -std=c11 -Wall -Werror "$t.c" -lm -o "$tmp/$t"
    "$tmp/$t"
done
gcc -std=c11 -O2 -Wall -Werror -Wno-unused-function remote_test.c -lm -o "$tmp/remote"
"$tmp/remote" | python3 -c 'import json,sys; d=json.load(sys.stdin); assert len(d["paths"])==100 and len(d["bins"])==24 and d["neighbors"][0][24]==1 and len(d["directFixes"])==2 and d["bins"][0][6]==19 and d["bins"][23][43]==180; print("PASS: priority, cancellation, limits, routes, coverage JSON and rotation")'
gcc -std=c11 -O2 -Wall -Werror journal_test.c -o "$tmp/journal"
"$tmp/journal" >"$tmp/pages"
node stats_test.js "$tmp/pages"
node paths_test.js
sed '/^#include "mbedtls/d; /^static void task19/,$d' main/rc19.inc > "$tmp/rc19_sim.inc"
sed -n '/^static bool target.*{$/,/^}/p' main/radio.inc > "$tmp/trace22_sim.inc"
sed -n '/^static bool take19/,/^}/p' main/rc_gate.inc >> "$tmp/trace22_sim.inc"
gcc -std=c11 -O2 -Wall -Werror -Wno-unused-function -Wno-unused-variable -I"$tmp" rc19_test.c -lcrypto -lm -o "$tmp/rc19"
"$tmp/rc19"
