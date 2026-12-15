// m7: m5o_u16 + WIDE VECTOR BUS (= m6's load/store applied to m5o_u16).
//     ONE change vs m5o_u16: ports a/b/c become hls::vector<float,16> (512 bit),
//     so moving one matrix takes 64 beats instead of 1024. The compute loop
//     (k-i-j order, j pipelined + unroll 16) is copied unchanged from m5o_u16.
//     (vs m6: m6 has the wide bus but m4's compute, 1 MAC/cycle.)
//   Partitions:
//     a_buffer: load writes 16/cycle -> cyclic 8 (2 ports each)
//     b_buffer: load writes 16/cycle, compute reads 16/cycle -> cyclic 8
//     c_buffer: compute 16 reads + 16 writes/cycle -> cyclic 16
//   Prediction (before running): compute ~2048 cycles as in m5o_u16 (if m5o_u16
//     reaches II=1); data movement drops from ~4 x 1024 beats to ~4 x 64, so
//     m7 total << m5o_u16 total. Burst table: "Widen" should now succeed.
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

  float a_buffer[N * N];
  float b_buffer[N * N];
  float c_buffer[N * N];
#pragma HLS ARRAY_PARTITION variable=a_buffer dim=1 type=cyclic factor=8
#pragma HLS ARRAY_PARTITION variable=b_buffer dim=1 type=cyclic factor=8
#pragma HLS ARRAY_PARTITION variable=c_buffer dim=1 type=cyclic factor=16

load_a:
  for (int v = 0; v < NV; v++)
  {
#pragma HLS pipeline II=1
    vec_t t = a[v];
    for (int l = 0; l < VEC; l++)
      a_buffer[v * VEC + l] = t[l];
  }
load_b:
  for (int v = 0; v < NV; v++)
  {
#pragma HLS pipeline II=1
    vec_t t = b[v];
    for (int l = 0; l < VEC; l++)
      b_buffer[v * VEC + l] = t[l];
  }
init_c:
  for (int v = 0; v < NV; v++)
  {
#pragma HLS pipeline II=1
    for (int l = 0; l < VEC; l++)
      c_buffer[v * VEC + l] = 0;
  }

  // compute: identical to m5o_u16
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
#pragma HLS unroll factor=16
        c_buffer[i * N + j] += a_buffer[i * N + k] * b_buffer[k * N + j];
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
