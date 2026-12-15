#!/bin/bash
# Same as run.sh, but for the block matrix multiplication experiments.
cd "$(dirname "$0")"
if command -v vitis-run >/dev/null 2>&1; then
    vitis-run --mode hls --tcl run_block.tcl 2>&1 | tee run_block.log
elif command -v vitis_hls >/dev/null 2>&1; then
    vitis_hls -f run_block.tcl 2>&1 | tee run_block.log
else
    echo "Vitis HLS not found. Run 'source <Xilinx install>/settings64.sh' first."
    exit 1
fi
python3 parse_reports.py
