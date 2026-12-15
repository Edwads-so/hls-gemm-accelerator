#!/bin/bash
# run_batch.sh -- run one batch with run_batch.tcl, then collect the log/report
# evidence that docs/METHODOLOGY.md §4-§5 asks for into results_<batch>.txt.
#
# Usage (after sourcing the Vitis settings64.sh):
#   ./run_batch.sh m                   # m0..m5 baselines
#   ./run_batch.sh m5d                 # DEPENDENCE-false verification
#   ./run_batch.sh m5o                 # k-i-j (outer product) structural fix
#   ./run_batch.sh mv                  # wide-bus m6..m8n
#   VERSIONS="m0 m4" ./run_batch.sh m  # only some configs
#   ./run_batch.sh m collect           # NO Vitis run: rebuild results_m.txt from existing logs
set -u
cd "$(dirname "$0")"
B=${1:?usage: ./run_batch.sh <m|m5d|m5o|mv> [collect]}
MODE=${2:-run}
TOOLVER=""
LOG=run_$B.log
OUT=results_$B.txt

# --- Safety (docs/METHODOLOGY.md §4): never overwrite a folder that holds history ---
# open_project -reset DELETES old projects. Put an empty file named KEEP_HISTORY
# into any folder whose results must survive; this script then refuses to run there.
if [ -f KEEP_HISTORY ]; then
    echo "REFUSING to run in $(pwd): KEEP_HISTORY is present. Run in a fresh copy."
    exit 1
fi

# --- Pick the tool and record its version ---
if command -v vitis-run >/dev/null 2>&1; then
    RUN=(vitis-run --mode hls --tcl run_batch.tcl)
    TOOLVER=""   # 2026.1 vitis-run has no -version option: taken from the log header below
elif command -v vitis_hls >/dev/null 2>&1; then
    RUN=(vitis_hls -f run_batch.tcl)
    TOOLVER=$(vitis_hls -version 2>&1 | head -3)
elif [ "$MODE" != collect ]; then
    echo "Vitis HLS not found. Run 'source <Xilinx install>/settings64.sh' first."
    exit 1
fi

# --- Back up old results before overwriting (docs/METHODOLOGY.md §4) ---
STAMP=$(date +%Y%m%d_%H%M%S)
[ -f "$OUT" ] && cp "$OUT" "results_${B}_bak_$STAMP.txt"

# --- Run (skipped in collect mode, which only re-reads the existing logs) ---
if [ "$MODE" != collect ]; then
    [ -f "$LOG" ] && cp "$LOG" "run_${B}_bak_$STAMP.log"
    BATCH=$B "${RUN[@]}" 2>&1 | tee "$LOG"
fi

# Tool version as printed at the top of the run log (works for vitis-run and vitis_hls)
[ -z "$TOOLVER" ] && TOOLVER=$(grep -m3 -E "vitis-run v|HLS Build|SW Build|Vitis HLS - High-Level" "$LOG")

# Which configs actually ran (from the marker lines printed by run_batch.tcl)
VS=$(sed -n 's/^BATCH_CONFIG: //p' "$LOG")
PRJS=$(for v in $VS; do echo "prj_$v"; done)

# Lines of run_<batch>.log that belong to one config
section() { awk -v v="$1" '/^BATCH_CONFIG: /{on=($2==v)} on' "$LOG"; }

# ev <version> <regex>: grep the per-project sol.log (docs/METHODOLOGY.md §5); if this tool
# version keeps no sol.log, fall back to that config's part of run_<batch>.log.
ev() {
    local v=$1 pat=$2 f=prj_$1/sol/sol.log
    if [ -f "$f" ]; then
        grep -H -E "$pat" "$f"
    else
        section "$v" | grep -E "$pat" | sed "s|^|$LOG[$v]: |"
    fi | cut -c1-320
}

{
  echo "##### $OUT"
  echo "date: $(date)   host: $(hostname)   dir: $(pwd)"
  echo "tool:"; echo "$TOOLVER"
  echo "configs: $(echo $VS)"
  grep -E "^BATCH_(TIME|FAILED):" "$LOG"
  echo
  echo "===== 1. Summary (csynth.xml + cosim.rpt) ====="
  python3 parse_reports.py $PRJS
  echo
  echo "===== 2. Final II per pipelined loop (HLS 200-1470) ====="
  for v in $VS; do ev "$v" "200-1470"; done
  echo
  echo "===== 3. II violations (HLS 200-880 dependence / 200-885 memory ports) ====="
  for v in $VS; do ev "$v" "200-880|200-885"; done
  echo
  echo "===== 3b. Timing: est. clock (200-871), unmet paths (200-887), float cores ====="
  echo "  (2026.1 lesson: II=1 can be bought with a 1-cycle fadd -> est. clock ~100 ns)"
  for v in $VS; do
    ev "$v" "200-871" | head -1
    echo "  $v cores: $(grep -h -o -E '\|f(add|mul)_[a-z0-9_]*' prj_$v/sol/syn/report/*csynth.rpt 2>/dev/null | sort -u | tr -d '|' | tr '\n' ' ')"
  done
  echo
  echo "===== 4. Flatten / burst / widen messages ====="
  for v in $VS; do ev "$v" "Cannot flatten|200-1603|214-115|214-230|214-353" | head -20; done
  echo
  echo "===== 5. M_AXI burst table (csynth.rpt) ====="
  for v in $VS; do
    echo "--- $v"
    sed -n "/M_AXI Burst Information/,/Bind Op Report/p" prj_$v/sol/syn/report/csynth.rpt 2>/dev/null | grep -E "^\|" | sed -E "s/ +/ /g" | head -30
  done
  echo
  echo "===== 6. cosim: report row vs. TESTBENCH verdict ====="
  echo "  (2026.1 lesson: cosim.rpt said Pass while the testbench printed FAIL;"
  echo "   the verdict that counts is the testbench line of the cosim run = last PASS/FAIL)"
  for v in $VS; do
    rpt=$(grep -h "Verilog" prj_$v/sol/sim/report/*cosim.rpt 2>/dev/null | awk -F'|' '{gsub(/ /,"",$3); print $3}')
    tb=$(section "$v" | grep -E "^PASS|FAIL:" | tail -1)
    flag=""; case "$rpt/$tb" in Pass/FAIL*) flag="   <-- MISMATCH: report Pass, testbench FAIL";; esac
    printf "  %-10s rpt=%-5s tb=%s%s\n" "$v" "${rpt:--}" "${tb:--}" "$flag"
  done
  for v in $VS; do grep -H "Verilog" prj_$v/sol/sim/report/*cosim.rpt 2>/dev/null; done
  echo
  echo "===== 7. Testbench output + errors (csim and cosim) ====="
  for v in $VS; do
    echo "--- $v"
    section "$v" | grep -E "max abs difference|^PASS|FAIL:|mismatch|ERROR|!!!!!" | head -12
  done
} > "$OUT" 2>&1

cat "$OUT"
echo "===== BATCH $B DONE ====="
