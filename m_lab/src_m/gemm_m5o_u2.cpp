// m5o_u2: m5_u2 + loop order k-i-j instead of i-k-j (outer product).
//   ONE change vs m5_u2: kloop and row are swapped. Partitions, unroll factor,
//   pipeline pragma and buffers are identical, so any difference comes from
//   the loop order alone.
//   Why: in m5_u2 the same c_buffer[i*N+j] is updated again after only
//   N/2 = 16 pipelined iterations (next k, same i). With k outermost, the
//   same element is updated again only in the next k, i.e. after
//   N*N/2 = 512 pipelined iterations, far more than the recurrence path L = 5..6 cycles (from m5 logs).
//   This is the structural fix (docs/METHODOLOGY.md §3) instead of DEPENDENCE false (m5d).
//   Hypothesis / prediction (written before running):
//     H1 (dependence analysis is accurate): Final II = 1, no HLS 200-880 on
//        c_buffer, cosim PASS, cycles ~ 32768/2 + data movement.
//     H2 (tool-inserted reuse_reg is the real limit, as in m5): 200-880 still
//        reports c_buffer / reuse_reg with a small distance and II > 1 even
//        though the true distance is 512. Comparing with m5d_u2 then
//        separates "tool analysis" from "real dependence".
#include "gemm_m.h"

void gemm(float a[N * N], float b[N * N], float c[N * N])
{
#pragma HLS INTERFACE m_axi port=a offset=slave bundle=data0
#pragma HLS INTERFACE s_axilite register port=a bundle=ctrl
#pragma HLS INTERFACE m_axi port=b offset=slave bundle=data1
#pragma HLS INTERFACE s_axilite register port=b bundle=ctrl
#pragma HLS INTERFACE m_axi port=c offset=slave bundle=data2
#pragma HLS INTERFACE s_axilite register port=c bundle=ctrl
#pragma HLS INTERFACE s_axilite register port=return bundle=ctrl

  float a_buffer[N * N];
  float b_buffer[N * N];
  float c_buffer[N * N];

  // b_buffer: 2 reads per cycle fit in the 2 memory ports, no partition needed
#pragma HLS ARRAY_PARTITION variable=c_buffer dim=1 type=cyclic factor=2

  // data movement
load_a:
  for (int i = 0; i < N * N; i++)
#pragma HLS pipeline
    a_buffer[i] = a[i];
load_b:
  for (int i = 0; i < N * N; i++)
#pragma HLS pipeline
    b_buffer[i] = b[i];
init_c:
  for (int i = 0; i < N * N; i++)
#pragma HLS pipeline
    c_buffer[i] = 0;

  // compute: k outermost (outer product), then i, then j
kloop:
  for (int k = 0; k < N; k++)
  {
  row:
    for (int i = 0; i < N; i++)
    {
    jloop:
      for (int j = 0; j < N; j++)
      {
#pragma HLS pipeline II=1
#pragma HLS unroll factor=2
        c_buffer[i * N + j] += a_buffer[i * N + k] * b_buffer[k * N + j];
      }
    }
  }

  // data movement
store_c:
  for (int i = 0; i < N * N; i++)
#pragma HLS pipeline
    c[i] = c_buffer[i];
}
