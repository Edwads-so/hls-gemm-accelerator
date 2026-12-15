#!/bin/bash
# smoke.sh -- run smoke.tcl and show only the lines that matter.
cd "$(dirname "$0")"
if command -v vitis-run >/dev/null 2>&1; then
    vitis-run --mode hls --tcl smoke.tcl > smoke.log 2>&1
else
    vitis_hls -f smoke.tcl > smoke.log 2>&1
fi
grep -E "SMOKE_|ERROR|200-1023|license|max abs difference|^PASS|FAIL:" smoke.log | head -20
