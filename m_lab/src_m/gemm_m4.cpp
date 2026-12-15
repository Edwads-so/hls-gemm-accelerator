// m4: m2 + loop interchange (i, k, j order) and pipeline the j loop.
//     Consecutive iterations update DIFFERENT c_buffer elements, so the
//     float-add recurrence no longer limits II (like v5c).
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
