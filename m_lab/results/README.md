# Evidence files

| Folder | Content |
|---|---|
| `2026.1/results_{m,m5d,m5o,mv}.txt` | Output of `run_batch.sh` for every 2026.1 configuration: summary tables, II and dependence messages, timing and core latencies, burst tables, cosim rows and testbench verdicts. Server paths are replaced by `<run-dir>`, `<server>` and `<xilinx>`. |
| `2023.1/results_m_2023.1_excerpt.txt` | m0–m5 under Vitis HLS 2023.1: the summary table, final II, `200-880` violations and the m5_u2 instance table, transcribed from the run logs. |

The two tool versions schedule the same source differently (see [`../../docs/report-2026-12.md`](../../docs/report-2026-12.md) §3). Always compare cycles together with the estimated clock.
