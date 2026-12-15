#!/bin/bash
# Short alias: same as ./run_batch.sh m5o
# (VERSIONS="..." still works). Writes results_m5o.txt.
exec "$(dirname "$0")/run_batch.sh" m5o
