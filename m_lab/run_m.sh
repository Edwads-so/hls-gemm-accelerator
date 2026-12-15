#!/bin/bash
# Short alias: same as ./run_batch.sh m
# (VERSIONS="..." still works). Writes results_m.txt.
exec "$(dirname "$0")/run_batch.sh" m
