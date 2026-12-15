// m0: realistic interface, but the compute loops read/write DDR DIRECTLY
//     (no on-chip buffer), nothing pipelined. Baseline.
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

row:
  for (int i = 0; i < N; i++)
  {
#pragma HLS pipeline off
  col:
    for (int j = 0; j < N; j++)
    {
#pragma HLS pipeline off
      float sum = 0;
    product:
      for (int k = 0; k < N; k++)
      {
#pragma HLS pipeline off
        sum += a[i * N + k] * b[k * N + j];   // every access goes to DDR
      }
      c[i * N + j] = sum;
    }
  }
}
