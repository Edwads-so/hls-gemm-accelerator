# Methodology

These are the rules every experiment in this repository follows. The source files and scripts refer to them as `docs/METHODOLOGY.md §N`.

## §1 Principles

1. **One change per version.** Each new version differs from its parent in exactly one design decision, and its header comment names that change. This way any difference in the reports can be attributed to that one change.
2. **Evidence before explanation.** A conclusion is never inferred from final numbers alone. Every claim quotes the exact log line or report table that supports it, and gives the file it came from.
3. **Predict, then run.** Verification experiments state a hypothesis and a numeric prediction in the source header *before* synthesis. Outcomes are recorded as *confirmed*, *refuted* or *revised*. A refuted claim is stated as refuted.
4. **Never destroy history.** Results from older tool versions are never overwritten (see §4).

## §2 Layout and naming

- One source file per version, `gemm_<version>.cpp`, with project directory `prj_<version>`.
- Every source starts with a header comment covering four things: what changed relative to the parent version, why, the expected effect, and (for verification versions) the hypothesis and prediction.
- Every loop has a label (`load_a:`, `row:`, `kloop:`, `jloop:`, `store_c:`), because HLS reports and logs name loops by their label.
- Problem size is fixed at `N = 32` unless the experiment is specifically about size.

## §3 HLS coding rules

**Interface.** Every m-series top function uses AXI4 master ports to DDR and an AXI4-Lite control port, with explicit on-chip buffers:

```cpp
void gemm(float a[N * N], float b[N * N], float c[N * N])
{
#pragma HLS INTERFACE m_axi port=a offset=slave bundle=data0
#pragma HLS INTERFACE s_axilite register port=a bundle=ctrl
#pragma HLS INTERFACE m_axi port=b offset=slave bundle=data1
#pragma HLS INTERFACE s_axilite register port=b bundle=ctrl
#pragma HLS INTERFACE m_axi port=c offset=slave bundle=data2
#pragma HLS INTERFACE s_axilite register port=c bundle=ctrl
#pragma HLS INTERFACE s_axilite register port=return bundle=ctrl
  float a_buffer[N * N]; float b_buffer[N * N]; float c_buffer[N * N];
  // load (pipelined, contiguous -> burst) / compute / store (pipelined, contiguous -> burst)
}
```

- **Data movement.** Load and store loops access DDR contiguously, so bursts are inferred, and they carry `#pragma HLS pipeline`.
- **No automatic pipelining.** Every Tcl script sets `config_compile -pipeline_loops 0`, so nothing is pipelined unless a pragma asks for it. Baselines say `#pragma HLS pipeline off` explicitly.
- **Array partitioning.**
  - Partition the dimension whose index becomes constant after unrolling.
  - Cyclic factor = accesses per cycle ÷ 2, because a BRAM has two ports.
  - For read-modify-write buffers, factor = number of parallel lanes.
- **Dependences.** Never apply `DEPENDENCE ... dependent=false` to a dependence that is real. It produces wrong hardware that passes C simulation and fails only in RTL co-simulation. (The m5d experiment demonstrates this.)
- **Floating-point accumulation.** An fadd recurrence with latency L and distance d forces II ≥ ⌈L/d⌉. Fix it structurally (loop interchange, outer-product order), not with pragmas.
- **Testbench.**
  - Random float inputs in [−1, 1].
  - A result counts as wrong when `|diff| > 1e-4`.
  - Print `PASS` or `FAIL: <n> mismatches`, and return the error count.
  - Packed (vector) variants also check the packing.

## §4 Running experiments

- **Flow per version:** `csim_design` → `csynth_design` → `cosim_design`. Co-simulation is mandatory for the m-series, because C synthesis does not model AXI/DDR behaviour. For example, m0 is estimated at 633,928 cycles by csynth and measured at 765,073 by cosim.
- **Batch scripts.**
  - Everything for one config (`open_project`, `set_part`, `create_clock`, …) sits inside one `catch {}`, so a failing config never aborts the batch.
  - `VERSIONS="a b"` runs a subset.
  - `-D` flags are passed to both the design and the testbench.
- **Smoke test first.** `smoke.sh` (about one minute) checks part/license setup and an `hls::vector` C simulation before any long batch is launched.
- **History safety.** `open_project -reset` deletes the old project. Folders whose results must survive contain a `KEEP_HISTORY` marker, and `run_batch.sh` refuses to run in them. Previous `results_*.txt` files are backed up before they are overwritten. Each results file records the tool version.
- **Tool versions are not comparable.** After a tool upgrade, re-run the baselines before comparing new variants against them.
- **Rules added after the 2026.1 migration** (see [report-2026-12.md](report-2026-12.md)):
  - **Never compare cycle counts without the estimated clock and the bound fadd/fmul core latency.** Report wall-clock time = cycles × max(target clock, estimated clock).
  - **The co-simulation verdict is the testbench's own `PASS`/`FAIL` line from the cosim run, not `cosim.rpt`.** Vitis HLS 2026.1 reported `PASS` after the testbench had printed `FAIL: 1024 mismatches`. `run_batch.sh` flags such mismatches.

## §5 Log analysis protocol

**Where the evidence is**

| File | Answers |
|---|---|
| `prj_x/sol/sol.log` | **why**: every compile and scheduling message for the project |
| `prj_x/sol/syn/report/csynth.rpt` | **what**: latency, II, resources, timing, and the *M_AXI Burst Information* table |
| `prj_x/sol/syn/report/<func>_csynth.rpt` | per-function and per-loop detail, instance latencies |
| `prj_x/sol/sim/report/*cosim.rpt` | measured cycles |
| `prj_x/sol/.autopilot/db/*.verbose.rpt` | deepest detail, used only when needed |

**Key message IDs**

| Message | Meaning |
|---|---|
| `HLS 200-1470 Pipelining result: Target II, Final II, Depth` | achieved II for each pipelined loop |
| `HLS 200-880 … carried dependence (II, distance, offset) … on <var>` | II limited by a **dependence**; the message names the variable and the distance |
| `HLS 200-885 … limited memory ports` | II limited by **BRAM ports**, so partitioning is needed |
| `HLS 200-871 Estimated clock period (x ns) exceeds the target` | timing problem; always read this next to the II |
| `HLS 200-1016` / `200-887` | critical path and the operations that miss the clock |
| `HLS 214-115 Multiple burst reads/writes of length L` | a burst was inferred |
| burst table `Fail / 214-230 Stride is incompatible` | a burst failed because the access is not contiguous |
| burst table `Widen Fail / 214-353` | the bus was not widened (scalar port) |
| `reuse_regN` / `reuse_selectN` in a violation or path | a **tool-inserted** forwarding variable that does not exist in the source |
| core name `fadd_32ns_32ns_32_<L>_…` | latency L of the bound floating-point adder |

**Procedure (no step is skipped)**

1. **Observation:** state the number from the report.
2. **Log evidence:** quote the exact line(s) and name the file.
3. **Explanation:** connect the evidence to a hardware cause.
4. **Arithmetic check:** recompute the cycle count (iterations × II + depth + data movement) and confirm it matches the report.
5. **Verification experiment:** where possible, build a minimal one-change version with a written prediction.
6. **Record the outcome** as confirmed, refuted or revised.
