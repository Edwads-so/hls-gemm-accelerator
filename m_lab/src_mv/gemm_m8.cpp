// m8: TRANSPOSED A + STREAMING. DDR holds A transposed, so column k of A
//     is row k of A^T: a contiguous 32-float run = 2 wide beats.
//     For each k we read only row k of A^T and row k of B (4 beats total),
//     then do the outer-product update of all of C.
//     On-chip storage: C (1024 floats) + two rows (64 floats), instead of
//     three full matrices. Every A and B element is still read from DDR
//     exactly once; C stays on chip for all 32 updates (data reuse).
//     Cost: a short DDR read inside every k iteration (32 times).
//   ONE change vs m7: data movement (A transposed in DDR, A/B streamed one row
//     per k instead of loaded whole). Compute loop form is the same as m7.
//   Prediction (before running): BRAM drops (no a_buffer / b_buffer). Latency
//     slightly ABOVE m7: per k, row/jloop is a separate 64-iteration pipeline
//     plus AXI read latency for 4 beats, i.e. ~32 x (64 + depth + read latency).
#include "gemm_mv.h"

void gemm(vec_t a[NV], vec_t b[NV], vec_t c[NV])
{
#pragma HLS INTERFACE m_axi port=a offset=slave bundle=data0
#pragma HLS INTERFACE s_axilite register port=a bundle=ctrl
#pragma HLS INTERFACE m_axi port=b offset=slave bundle=data1
#pragma HLS INTERFACE s_axilite register port=b bundle=ctrl
#pragma HLS INTERFACE m_axi port=c offset=slave bundle=data2
#pragma HLS INTERFACE s_axilite register port=c bundle=ctrl
#pragma HLS INTERFACE s_axilite register port=return bundle=ctrl

  float c_buffer[N * N];
#pragma HLS ARRAY_PARTITION variable=c_buffer dim=1 type=cyclic factor=16

init_c:
  for (int v = 0; v < NV; v++)
  {
#pragma HLS pipeline II=1
    for (int l = 0; l < VEC; l++)
      c_buffer[v * VEC + l] = 0;
  }

kloop:
  for (int k = 0; k < N; k++)
  {
    float a_col[N];   // column k of A  (= row k of A^T)
    float b_row[N];   // row k of B
#pragma HLS ARRAY_PARTITION variable=a_col dim=1 type=cyclic factor=8
#pragma HLS ARRAY_PARTITION variable=b_row dim=1 type=cyclic factor=8

  load_rows:
    for (int v = 0; v < N / VEC; v++)
    {
#pragma HLS pipeline II=1
      vec_t ta = a[k * (N / VEC) + v];   // contiguous in DDR thanks to the transpose
      vec_t tb = b[k * (N / VEC) + v];
      for (int l = 0; l < VEC; l++)
      {
        a_col[v * VEC + l] = ta[l];
        b_row[v * VEC + l] = tb[l];
      }
    }

    // compute: same loop form as m7, but A/B come from the row buffers
  row:
    for (int i = 0; i < N; i++)
    {
    jloop:
      for (int j = 0; j < N; j++)
      {
#pragma HLS pipeline II=1
#pragma HLS unroll factor=16
        c_buffer[i * N + j] += a_col[i] * b_row[j];
      }
    }
  }

store_c:
  for (int v = 0; v < NV; v++)
  {
#pragma HLS pipeline II=1
    vec_t t;
    for (int l = 0; l < VEC; l++)
      t[l] = c_buffer[v * VEC + l];
    c[v] = t;
  }
}
