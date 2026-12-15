#!/bin/bash
# Picks whichever Vitis HLS command exists on this machine.
cd "$(dirname "$0")"
if command -v vitis-run >/dev/null 2>&1; then
    vitis-run --mode hls --tcl run_all.tcl 2>&1 | tee run.log
elif command -v vitis_hls >/dev/null 2>&1; then
    vitis_hls -f run_all.tcl 2>&1 | tee run.log
else
    echo "Vitis HLS not found. Run 'source <Xilinx install>/settings64.sh' first."
    exit 1
fi
python3 parse_reports.py
