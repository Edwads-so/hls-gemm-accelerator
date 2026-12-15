#!/bin/bash
# Short alias: same as ./run_batch.sh m5d
# (VERSIONS="..." still works). Writes results_m5d.txt.
exec "$(dirname "$0")/run_batch.sh" m5d
