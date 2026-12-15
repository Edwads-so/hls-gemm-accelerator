#!/bin/bash
# Short alias: same as ./run_batch.sh mv
# (VERSIONS="..." still works). Writes results_mv.txt.
exec "$(dirname "$0")/run_batch.sh" mv
