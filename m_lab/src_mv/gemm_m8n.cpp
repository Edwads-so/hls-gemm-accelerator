// m8n: same as m8, but A is NOT transposed and port a is a plain float array.
//      Column k of A is a[0*N+k], a[1*N+k], ... : addresses jump by N = 32
//      floats, so no burst and no wide beats: 32 separate DDR reads per k.
//      Compare with m8 to see the effect of the DRAM access pattern alone.
//   ONE change vs m8: A is read untransposed (strided), everything else equal.
//   Prediction (before running): burst table shows the a reads as Fail
//     (stride, like b in m0); latency > m8 because each k needs 32 single
//     AXI reads instead of 2 wide beats.
#include "gemm_mv.h"

void gemm(float a[N * N], vec_t b[NV], vec_t c[NV])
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
    float a_col[N];
    float b_row[N];
#pragma HLS ARRAY_PARTITION variable=b_row dim=1 type=cyclic factor=8

  load_a_col:
    for (int i = 0; i < N; i++)
    {
#pragma HLS pipeline II=1
      a_col[i] = a[i * N + k];           // strided access: jumps 32 floats each time
    }
  load_b_row:
    for (int v = 0; v < N / VEC; v++)
    {
#pragma HLS pipeline II=1
      vec_t tb = b[k * (N / VEC) + v];
      for (int l = 0; l < VEC; l++)
        b_row[v * VEC + l] = tb[l];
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
