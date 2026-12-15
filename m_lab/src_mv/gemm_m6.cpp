// m6: m4 + WIDE VECTOR BUS. Load/store move 16 floats per beat,
//     so moving one matrix takes 64 beats instead of 1024.
//     Compute is exactly m4 (i, k, j order; j pipelined; 1 MAC per cycle).
//     Buffers are split cyclic by 8 so a beat's 16 floats can be written
//     in one cycle (8 memories x 2 ports).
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
#pragma HLS ARRAY_PARTITION variable=c_buffer dim=1 type=cyclic factor=8

  // data movement: one 512-bit beat per cycle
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

  // compute (same as m4)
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
        c_buffer[i * N + j] += a_buffer[i * N + k] * b_buffer[k * N + j];
      }
    }
  }

  // data movement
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
