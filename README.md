# HLS GEMM Accelerator

**Step-by-step optimization of an FPGA matrix-multiplication kernel with Vitis HLS, where every claim is backed by synthesis logs.**

![Vitis HLS 2026.1](https://img.shields.io/badge/Vitis%20HLS-2026.1%20%7C%202023.1-c41e3a)
![Target](https://img.shields.io/badge/target-Zynq--7000%20xc7z020-1f2328)
![Language](https://img.shields.io/badge/C%2B%2B-HLS-00599c)
![Interface](https://img.shields.io/badge/interface-AXI4%20m__axi%20%2B%20AXI--Lite-6e7781)
![License](https://img.shields.io/badge/license-MIT-2da44e)

A 32×32 single-precision GEMM for a Zynq-7000 FPGA (xc7z020, 100 MHz), built as an accelerator with AXI4 master ports to DDR. It goes from a naive kernel to a **329× faster** design in 38 versions, and **each version changes exactly one thing**. Every speed-up or slow-down is explained from the tool's own evidence: the II and dependence messages, the burst tables, the critical paths and RTL co-simulation, all checked with cycle arithmetic.

<p align="center"><img src="docs/figures/journey.svg" alt="Time per 32x32 GEMM: m0 7.32 ms, m1 3.72 ms, m3 1.65 ms (timing not met), m4 349 µs, m5o_u16 41.5 µs, m7 22.3 µs" width="860"></p>

## Highlights

- **329× end-to-end speed-up at a met 100 MHz timing target.** m0 takes 732,249 cycles; m7 takes 2,229 cycles in RTL co-simulation. The gains come from on-chip buffering, loop interchange, an outer-product loop order with 16 MACs per cycle, and a 512-bit AXI bus.
- **Found that a tool upgrade can make cycle counts misleading.** Vitis HLS 2026.1 reports `II = 1` for designs where 2023.1 reported `II = 4`. It gets there by binding the floating-point adder with latency 1, which raises the estimated clock to **101 ns**. The cycle count falls by 3.7×, but the actual run time grows by **2.7×**. [→ details](#1-ii--1-can-be-bought-with-a-101-ns-clock)
- **Caught a co-simulation false pass.** For two designs, the testbench printed `FAIL: 1024 mismatches`, yet the tool's report said `PASS`. The experiment scripts now take the testbench's own verdict and flag any disagreement. [→ details](#3-a-co-simulation-pass-that-was-a-fail)
- **Hypotheses are predicted before they are tested.** Each verification version records its hypothesis and a numeric prediction in the source header before synthesis. Results are logged as confirmed, refuted or revised: 13 of 21 configurations in the latest batch matched their prediction, and the other 8 were explained from the logs.

## Results at a glance

Vitis HLS 2026.1, RTL co-simulation cycles. Time = cycles × max(10 ns, estimated clock).

| Version | One change vs. its parent | Cycles | Est. clock | Time | vs. m0 |
|---|---|---:|---:|---:|---:|
| m0 | naive: every access goes to DDR | 732,249 | 7.30 ns | 7.32 ms | 1× |
| m1 | on-chip BRAM buffers | 371,825 | 7.30 ns | 3.72 ms | 2.0× |
| m2 | pipelined load/store loops → AXI bursts | 364,650 | 7.30 ns | 3.65 ms | 2.0× |
| m3 | pipelined inner product loop | 34,864 | **47.44 ns** ⚠ | 1.65 ms | 4.4× |
| m4 | loop interchange i-k-j | 34,870 | 7.40 ns | 349 µs | 21× |
| m5o_u16 | k-i-j outer-product order, 16 MACs/cycle | 4,150 | 7.30 ns | 41.5 µs | 176× |
| m6 | m4 + 512-bit AXI bus | 32,950 | 7.40 ns | 330 µs | 22× |
| **m7** | **m5o_u16 + 512-bit AXI bus** | **2,229** | 7.30 ns | **22.3 µs** | **329×** |
| m8 | m7 + transposed A, row streaming (−32 BRAM18K) | 2,760 | 7.30 ns | 27.6 µs | 265× |
| m8n | m8 with A *not* transposed (strided reads) | 4,359 | 7.30 ns | 43.6 µs | 168× |

⚠ = timing not met (the floating-point adder was squeezed into fewer cycles). Full tables, including m5_uF, m5d_uF and m5o_uF for F = 2/4/8/16: [`docs/report-2026-12.md`](docs/report-2026-12.md). Raw evidence: [`m_lab/results/`](m_lab/results/).

## How the versions relate

Each arrow is exactly one change. This is what makes every difference in the reports attributable.

```mermaid
flowchart LR
    m0["m0<br/>naive, DDR direct"] --> m1["m1<br/>BRAM buffers"] --> m2["m2<br/>burst load/store"] --> m3["m3<br/>pipeline product"] --> m4["m4<br/>interchange i-k-j"]
    m4 -->|"512-bit bus"| m6["m6"]
    m4 -->|"unroll j by F"| m5["m5_uF"]
    m5 -->|"DEPENDENCE false"| m5d["m5d_uF<br/>verification"]
    m5 -->|"k-i-j order"| m5o["m5o_uF"]
    m5o -->|"F = 16, 512-bit bus"| m7["m7<br/>best"]
    m7 -->|"A transposed in DDR,<br/>row streaming"| m8["m8"]
    m8 -->|"A not transposed"| m8n["m8n"]
```

## Key findings

### 1. "II = 1" can be bought with a 101 ns clock

<p align="center"><img src="docs/figures/clock_for_ii.svg" alt="Apparent vs actual time: m5_u2 under 2023.1 takes 678 µs; under 2026.1 it looks like 185 µs but actually takes 1.87 ms because the clock is 101 ns" width="860"></p>

For the same source (`m5_u2`, j-loop unrolled by 2), both tool versions find the same conservative carried dependence on `c_buffer`. Both also insert register forwarding (`reuse_reg2` in 2023.1, `reuse_select10` in 2026.1). They then resolve the conflict in opposite ways:

| | Vitis HLS 2023.1 | Vitis HLS 2026.1 |
|---|---|---|
| `HLS 200-1470` final II / depth | 4 / 14 | **1 / 7** |
| Bound adder core | `fadd_32ns_32ns_32_5_full_dsp` (latency 5) | `fadd_32ns_32ns_32_1_full_dsp` (latency **1**) |
| Estimated clock (`HLS 200-871`) | 9.09 ns | **101.28 ns** |
| Cycles × clock | 67,825 × 10 ns = **0.68 ms** | 18,478 × 101.3 ns = **1.87 ms** |

The 2026.1 critical path (`HLS 200-1016`) shows where the time goes: `c_buffer_load 3.25 ns → reuse_select10 0.70 ns → fadd 94.08 ns → store`. The cycle count improved by 3.7×, while the real run time got 2.7× worse. As a result, the methodology now **never compares cycle counts without the estimated clock and the bound core latency**.

### 2. Loop order beats pragmas, except where the tool does not let it

Unrolling the j-loop of the i-k-j kernel (m5_uF) brings the same `c_buffer` element back after only N/F iterations. Two fixes were tested side by side:

- **m5d_uF** adds `DEPENDENCE false`. It is correct only when the real reuse distance, in cycles, is at least the add-recurrence path L = 5–6 cycles. L was derived from the `200-880` messages before the run.
  - u2 (16 cycles) and u4 (8 cycles): **PASS**
  - u8 (4 cycles) and u16 (2 cycles): **FAIL** with wrong results

  This matches the prediction, which had been revised in advance.
- **m5o_uF** changes only the loop order to k-i-j (outer product), which stretches the reuse distance to N²/F iterations.
  - At **F = 16** this removes the forwarding entirely: II = 1, fadd latency 5, 7.30 ns, **4,150 cycles**.
  - At F = 2/4/8, 2026.1 still inserts `reuse_select10`. That shows the limit there comes from the tool's own transformation, not from the dependence in the code.

### 3. A co-simulation "PASS" that was a FAIL

```
FAIL: 1024 mismatches
INFO: [COSIM 212-1000] *** C/RTL co-simulation finished: PASS ***
```

Under 2026.1, `cosim.rpt` reported Pass for m5d_u8 and m5d_u16 although the RTL produced wrong results (max abs error 4.24 and 5.11). The batch scripts now take the testbench's own verdict from the cosim run and flag every disagreement as `MISMATCH`.

### 4. A wide bus pays off only once compute is fast

- **m4 → m6** changes only the bus width. Cycles drop from 34,870 to 32,950 (−5.5%), but BRAM18K grows from 10 to 106: each 512-bit read adapter costs 29 BRAM18K, and the gain is small because m4 is compute-bound.
- **m5o_u16 → m7** is the same change: **1.86×** faster. With compute at 16 MACs per cycle, data movement had grown to about half the run.
- **m8** keeps only C on chip (N² + 2N floats instead of 3N²). It is 24% slower than m7 because the pipeline fills and drains 32 times, and it saves 32 BRAM18K.
- **m8n** reads A down its columns. The burst table shows `Fail | 214-230 | Stride is incompatible`. The cost is exactly 32 × 38 cycles = 1,216 cycles, because the single reads are issued one per cycle and are not serialized.

## Phase 1: GEMM fundamentals (`gemm_lab/`, Vitis HLS 2023.1)

Before moving to a realistic AXI interface, the classic optimizations were studied on an array-interface kernel. The examples follow Kastner et al., *Parallel Programming for FPGAs*, chapter 7.

| Versions | What was studied | Result |
|---|---|---|
| v0 → v3 (int) | pipelining, then the inner loop fully unrolled, then array reshape | 165,953 → 1,031 cycles (≈161×) |
| v4 (float) | the same pipeline with float | II = 4 from the fadd recurrence (`200-880` on `sum`) |
| v5a / v5b | interleaved partial sums, with and without `DEPENDENCE` | did not help: the dynamic index becomes a mux, and the tool renamed the variable |
| v5c | loop interchange i-k-j | removes the recurrence |
| v6_u2…u16 | partial unroll of the product loop | sub-linear (u16: only 2.46×), because the nest is no longer perfect and cannot be flattened |
| v7a…v7e | block matrix multiply with streams | 3,207 cycles. Block size 8 gives 932 cycles but uses 174% of the device's LUTs |

Phase 1 figures come from 2023.1 C synthesis and co-simulation; the raw Phase 1 logs are archived on the lab server.

## Repository layout

```
├── docs/
│   ├── METHODOLOGY.md         experiment and log-analysis rules (one change per version, evidence first)
│   ├── report-2026-12.md      full write-up of the 2026.1 batch: every prediction and its verdict
│   ├── predictions-2026-12.md predictions written before that batch ran
│   └── figures/               README charts + make_figures.py (no dependencies)
├── gemm_lab/                  Phase 1: array-interface GEMM, v0–v7 (int/float, block MM)
└── m_lab/                     Phase 2: AXI accelerator GEMM
    ├── src_m/                 m0–m5, m5d_uF, m5o_uF (32-bit AXI)
    ├── src_mv/                m6–m8n (512-bit AXI via hls::vector<float,16>)
    ├── run_batch.tcl/.sh      one batch runner: csim → csynth → cosim, evidence collection
    ├── smoke.sh               one-minute license + toolchain check
    └── results/               evidence from 2023.1 and 2026.1 runs
```

## Reproducing

Requirements: AMD Vitis HLS (2023.1 or 2026.1) with a license for `xc7z020clg400-1`, plus Python 3.

```bash
source <Vitis install>/settings64.sh
cd m_lab
./smoke.sh                       # expect SMOKE_PART_OK and SMOKE_CSIM_OK
./run_batch.sh m                 # m0–m5 baselines   (also: m5d, m5o, mv)
VERSIONS="m4 m7" ./run_batch.sh mv   # any subset
nohup ./run_all26.sh > out_all.txt 2>&1 &   # all 21 configs (~45 min)
./run_batch.sh mv collect        # rebuild results_mv.txt from existing logs, no re-run
```

Each `results_<batch>.txt` contains:

1. a summary table
2. the final II of each loop (`200-1470`)
3. dependence and port violations (`200-880/885`)
4. estimated clock and bound float-core latencies
5. flatten and burst messages, and the M_AXI burst table
6. co-simulation cycles, with the testbench verdict checked against the report verdict

Phase 1: `cd gemm_lab && ./run_everything.sh`.

## Acknowledgments

Independent research (EECS 199) at the University of California, Irvine, advised by Prof. Sitao Huang.

## License

[MIT](LICENSE)
