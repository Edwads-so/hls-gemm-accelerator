# Phase 1 — GEMM fundamentals (array interface)

A 32×32 matrix multiply `AB = A × B` with plain array ports, following chapter 7 of Kastner et al., *Parallel Programming for FPGAs*. The goal is to see what each classic HLS optimization does in the reports, one change at a time. Tool: Vitis HLS 2023.1, part `xc7z020clg400-1`, 10 ns.

| File | One change | What it shows |
|---|---|---|
| `src/gemm_v0.cpp` | baseline; every loop explicitly *not* pipelined | reference latency |
| `src/gemm_v1.cpp` | pipeline the innermost `product` loop | one multiply-add unit |
| `src/gemm_v2.cpp` | pipeline the `col` loop, so `product` is fully unrolled | needs many reads per cycle; limited by ports |
| `src/gemm_v3.cpp` | v2 + `ARRAY_RESHAPE` of A (dim 2) and B (dim 1) | 165,953 → 1,031 cycles over v0 (int) |
| `src/gemm_v4.cpp` | v1 with `float` | II = 4 from the fadd recurrence on `sum` |
| `src/gemm_v5a.cpp` | interleaved partial sums `part[k % L]` | does the tool see the distance-L dependence by itself? |
| `src/gemm_v5b.cpp` | v5a + `DEPENDENCE` distance hint | ignored: the dynamic index becomes a mux and the variable is renamed |
| `src/gemm_v5c.cpp` | loop interchange i-k-j | removes the recurrence; the same `acc[j]` comes back only every N iterations |
| `src/gemm_v6_u{2,4,8,16}.cpp` | pipeline + partial unroll ×F, A/B split cyclically by F/2 | sub-linear gain (u16: 2.46×), because the nest is no longer perfect and cannot be flattened |
| `src_block/block_v7a.cpp` | block MM with streams (book Fig. 7.5), no DATAFLOW, no pipeline | block baseline |
| `src_block/block_v7b.cpp` | pipeline the inner `j` loop of `partialsum` | one MAC per cycle |
| `src_block/block_v7c.cpp` | pipeline the middle `i` loop, with AB partitioned on dim 2 | BLOCK_SIZE MACs per cycle |
| `src_block/block_v7d.cpp` | pipeline the outer `k` loop: one outer product per cycle | 3,207 cycles; BLOCK_SIZE = 8 gives 932 cycles but 174% LUT |
| `src_block/block_v7e.cpp` | v7d + the book's `DATAFLOW` pragma | the `static` accumulator is treated as local inside the dataflow region |

## Running

```bash
source <Vitis install>/settings64.sh
./run_everything.sh            # run.sh (v0–v6) then run_block.sh (v7a–v7e)
VERSIONS="v4 v5c" ./run.sh     # a subset
python3 parse_reports.py       # summary table from prj_*/sol/syn/report/csynth.xml
```

Block-MM sizes can be changed per config in `run_block.tcl` with `-DSIZE_VAL=… -DBS_VAL=…`. The flags are applied to both the design and the testbench.
