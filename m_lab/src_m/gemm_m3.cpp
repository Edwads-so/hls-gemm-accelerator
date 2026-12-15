// m3: m2 + pipeline the innermost compute loop (product).
//     Expected: II limited by the float-add recurrence on 'sum' (like v4).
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

  // compute
row:
  for (int i = 0; i < N; i++)
  {
  col:
    for (int j = 0; j < N; j++)
    {
      float sum = 0;
    product:
      for (int k = 0; k < N; k++)
      {
#pragma HLS pipeline II=1
        sum += a_buffer[i * N + k] * b_buffer[k * N + j];
      }
      c_buffer[i * N + j] = sum;
    }
  }

  // data movement
store_c:
  for (int i = 0; i < N * N; i++)
#pragma HLS pipeline
    c[i] = c_buffer[i];
}
