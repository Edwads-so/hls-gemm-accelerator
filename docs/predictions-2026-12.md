# Server run 2026-12-07: plan and predictions (written BEFORE running)

Tool: Vitis HLS 2026.1, xc7z020clg400-1, 10 ns. Outcomes: [report-2026-12.md](report-2026-12.md).
All 21 configs passed a local C-level check (clang, pragmas ignored): max abs difference = 0.

## Version ladder (each arrow = exactly one change)

```
m4 (i-k-j, 1 MAC/cycle, II=1)
 ├─ m5_uF   : + unroll j by F            (2023.1: II=4 for F=2,4,8; II=3 for F=16)
 │   ├─ m5d_uF : + DEPENDENCE false on c_buffer   -> "is the dependence false?"
 │   └─ m5o_uF : + loop order k-i-j               -> structural fix, no pragma
 │        └─ m7 (= m5o_u16 + 512-bit bus)
 │             └─ m8  : + A transposed in DDR, A/B streamed per k (no full A/B buffers)
 │                  └─ m8n : A untransposed (strided column reads)
 └─ m6      : + 512-bit bus (compute unchanged)
```

Reuse distance of one `c_buffer` element (pipelined iterations before it is updated again):

| F | m5_uF / m5d_uF (i-k-j) | m5o_uF (k-i-j) |
|---|---|---|
| 2 | 16 | 512 |
| 4 | 8 | 256 |
| 8 | 4 | 128 |
| 16 | 2 | 64 |

fadd latency is about 4 cycles, so only m5_u16 (distance 2) has a real recurrence problem.

## Predictions

The reference non-compute overhead comes from m4 under 2023.1: 35,056 − 32,768 = **~2.3K cycles**.

| Config | Predicted II (jloop) | Predicted cosim cycles | Predicted status | What it tests |
|---|---|---|---|---|
| m0–m5_u16 | same as 2023.1 | within a few % of 2023.1 | Pass | 2026.1 baseline; differences get reported, not assumed |
| m5d_u2 / u4 | 1 | ~18.5K / ~10.3K | **Pass** | dependence reported in m5 is false |
| m5d_u8 | 1 | ~6.2K | **Fail** (revised 12-14, see below) | true distance 4 cycles < recurrence path 5–6 cycles |
| m5d_u16 | 1 | ~4.3K | **Fail** (control) | true dependence (distance 2 < 4) gives wrong hardware |
| m5o_u2 / u4 / u8 / u16 | 1 (H1) | ~18.7K / ~10.5K / ~6.4K / ~4.3K | Pass | loop order alone removes the recurrence |
| m6 | 1 | ~33–35K (≤ m4) | Pass | wide bus barely helps a compute-bound design |
| m7 | 1 | ~2.3–3K (< m5o_u16) | Pass | once compute is fast, data movement dominates, so the wide bus matters |
| m8 | 1 | a bit above m7 | Pass | trades latency for much less BRAM (only C on chip) |
| m8n | 1 | above m8 | Pass | burst table shows a `Fail` (stride) for port a |

Alternative outcome **H2** for m5o: II stays > 1 and a `200-880` message names `reuse_reg` or `c_buffer` with a small distance, even though the true distance is ≥ 64. That would mean the limit comes from the tool's own forwarding transformation and not from the loop order. Under H2, `DEPENDENCE false` (m5d) would be the only way to reach II=1 for F=2..8.

## Evidence to collect for each config (automatic, in `results_<batch>.txt`)

1. Summary table (latency, cosim cycles, est. clock, resources)
2. `HLS 200-1470` (final II)
3. `HLS 200-880 / 200-885` (dependence vs. memory ports)
4. Flatten / burst / widen messages
5. Burst table
6. Cosim Pass/Fail
7. Testbench output

Any prediction that misses will be explained from these lines, not from the numbers alone.

## Revision 2026-12-14 (made BEFORE the first 2026.1 run, from the 2023.1 logs)

The 2026-12-07 run did not happen. The 2026.1 attempt on 2026-11-23 aborted at `set_part`
(license error), so no 2026.1 data exists yet. Re-reading the 2023.1 logs led to two changes:

1. **m5d_u8 is now predicted to FAIL cosim.** In `prj_m5_u*/sol/sol.log`, `HLS 200-880` rejects
   II=2 at distance 2, so the c_buffer load→fadd→store path L is greater than 4 cycles.
   m5_u16 reaches II=3 at distance 2, so L ≤ 6. For u8 at II=1, the real reuse distance is
   4 iterations = 4 cycles < L, so the dependence is real.
   u2 (16 cycles) and u4 (8 cycles) are both ≥ L, so they should still Pass.
2. **Overhead model.** In `prj_m5_u2/.../gemm_csynth.rpt`, load_a, load_b and init_c
   (1027/1027/1026 cycles) run **in parallel**:
   67620 = 1027 + 65546 (compute) + 1027 (store) + 20.
   A sequential schedule would give 69653.
   So the non-compute overhead is ~2.07K cycles (csynth), plus ~200 cycles in cosim.
   The compute part is (trips − 1) × II + depth. For m5_u2: 16383 × 4 + 14 = 65546 ✓.
