// m5_u2: m4 + unroll the j loop by 2 -> 2 multiply-adds per cycle.
//   b_buffer: 2 consecutive reads per cycle, 2 ports per memory
//             -> factor 2/2 = 1, i.e. no partition needed
//   c_buffer: 2 reads + 2 writes per cycle (read-modify-write)
//             -> cyclic partition factor 2 (each bank: 1 read + 1 write)
//   Watch: the same c_buffer element is now updated again after only
//   N/2 = 16 pipelined iterations. If that is smaller than the
//   float-add latency, the recurrence comes back and II > 1.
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
