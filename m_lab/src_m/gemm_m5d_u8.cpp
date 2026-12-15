// m5d_u8: m5_u8 + DEPENDENCE false on c_buffer (verification experiment).
//   Log evidence (m5_u8): HLS 200-880 reports a carried dependence on c_buffer with
//   distance = 2, but the same c_buffer[i*N+j] is only revisited after N/8 = 4
//   pipelined iterations.
//   Hypothesis (original): tool reports distance 2, true distance is 4: expect II=1, PASS
//   REVISED 2026-12-14, before running: the m5 logs show the c_buffer
//   load->fadd->store path L is 5..6 cycles (II=2 with distance 2 is rejected, so
//   L > 4; m5_u16 reaches II=3 with distance 2, so L <= 6). At II=1 a distance of
//   4 iterations is only 4 cycles < L, so the dependence is REAL for u8.
//   New prediction: II=1 but WRONG results -> cosim FAIL (like u16).
//   NOTE: DEPENDENCE false only tells the scheduler to ignore the dependence;
//   if the dependence is real, the hardware computes wrong values.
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

#pragma HLS ARRAY_PARTITION variable=b_buffer dim=1 type=cyclic factor=4
#pragma HLS ARRAY_PARTITION variable=c_buffer dim=1 type=cyclic factor=8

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

  // compute
row:
  for (int i = 0; i < N; i++)
  {
  kloop:
    for (int k = 0; k < N; k++)
    {
    jloop:
      for (int j = 0; j < N; j++)
      {
#pragma HLS pipeline II=1
#pragma HLS unroll factor=8
#pragma HLS DEPENDENCE variable=c_buffer type=inter dependent=false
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
