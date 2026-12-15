# Phase 2 — GEMM as an AXI accelerator

The same 32×32 float GEMM, now packaged as a real accelerator. It has three AXI4 master ports to DDR (`a`, `b`, `c`, each on its own bundle) and an AXI4-Lite control port. Every design moves data through explicit on-chip buffers. Results are measured with RTL co-simulation, because C synthesis does not model DDR traffic. See [`../docs/METHODOLOGY.md`](../docs/METHODOLOGY.md) for the rules every version follows.

## Versions

| File | One change vs. its parent |
|---|---|
| `src_m/gemm_m0.cpp` | baseline: the compute loops read and write DDR directly, nothing pipelined |
| `src_m/gemm_m1.cpp` | on-chip buffers: load A and B, compute, store C |
| `src_m/gemm_m2.cpp` | pipeline the load/store loops, which enables AXI bursts |
| `src_m/gemm_m3.cpp` | pipeline the inner `product` loop (the fadd recurrence limits II) |
| `src_m/gemm_m4.cpp` | loop interchange i-k-j, pipeline `jloop` → II = 1 |
| `src_m/gemm_m5_u{2,4,8,16}.cpp` | unroll `jloop` by F, with `c_buffer` cyclic F and `b_buffer` cyclic F/2 |
| `src_m/gemm_m5d_u{2,4,8,16}.cpp` | m5 + `DEPENDENCE variable=c_buffer inter false` (verification: is the dependence real?) |
| `src_m/gemm_m5o_u{2,4,8,16}.cpp` | m5 with the k-i-j (outer-product) order; only `kloop` and `row` are swapped |
| `src_mv/gemm_m6.cpp` | m4 + 512-bit bus (`hls::vector<float,16>`, 64 beats per matrix) |
| `src_mv/gemm_m7.cpp` | m5o_u16 + 512-bit bus |
| `src_mv/gemm_m8.cpp` | m7 with A transposed in DDR, and A/B streamed one row per k; only C stays on chip |
| `src_mv/gemm_m8n.cpp` | m8 with A *not* transposed: strided column reads (compile flag `-DA_SCALAR`) |

Every source file opens with a header comment giving the change, the reason for it, and the predicted effect. For verification versions it also states the hypothesis.

## Running

```bash
source <Vitis install>/settings64.sh
./smoke.sh                           # ~1 min: set_part (license) + C sim of an hls::vector design
./run_batch.sh m                     # batches: m | m5d | m5o | mv
VERSIONS="m5o_u16" ./run_batch.sh m5o
nohup ./run_all26.sh > out_all.txt 2>&1 &    # all four batches in one process
./run_batch.sh m collect             # rebuild results_m.txt from existing logs (no Vitis run)
```

`run_batch.tcl` puts every step of a config inside one `catch`, so one failing config never stops a batch. `run_batch.sh` refuses to run in a folder that contains a `KEEP_HISTORY` marker (`open_project -reset` deletes old projects), and it backs up previous results. Each `results_<batch>.txt` has seven sections:

| § | Content |
|---|---|
| 1 | summary: latency, cosim cycles, estimated clock, DSP/BRAM/FF/LUT |
| 2 | final II and depth per pipelined loop (`HLS 200-1470`) |
| 3 / 3b | dependence and port violations (`200-880/885`); estimated clock and bound fadd/fmul core latency |
| 4 / 5 | flatten and burst messages; the M_AXI burst table |
| 6 | cosim cycles, and the **testbench verdict checked against the report verdict** (`MISMATCH` flag) |
| 7 | testbench output from C sim and co-simulation |

## Results

- [`results/2026.1/`](results/2026.1/): all 21 configurations under Vitis HLS 2026.1 (2026-12-14).
- [`results/2023.1/`](results/2023.1/): m0–m5 under 2023.1 (excerpt).
- Analysis and verdicts: [`../docs/report-2026-12.md`](../docs/report-2026-12.md).
