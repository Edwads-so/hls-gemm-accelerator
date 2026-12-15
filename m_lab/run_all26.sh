#!/bin/bash
# run_all26.sh -- the full 2026.1 batch in ONE process (use with nohup).
# Order: baselines first (needed for every comparison), then the new experiments.
#   nohup ./run_all26.sh > out_all.txt 2>&1 &
cd "$(dirname "$0")"
for b in m m5d m5o mv; do
    ./run_batch.sh "$b"
done
cat results_m.txt results_m5d.txt results_m5o.txt results_mv.txt > results_all.txt
echo "===== ALL BATCHES DONE: results_all.txt ====="
