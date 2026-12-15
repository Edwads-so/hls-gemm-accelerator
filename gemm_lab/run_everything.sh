#!/bin/bash
# Runs ALL experiments in one go: GEMM v0-v6 (run.sh), then block v7a-v7e (run_block.sh).
# Usage (after loading the Vitis environment):
#   nohup ./run_everything.sh > out_all.txt 2>&1 &
cd "$(dirname "$0")"
./run.sh
./run_block.sh
echo "===== ALL DONE ====="
