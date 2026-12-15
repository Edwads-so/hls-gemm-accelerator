// m-series: 32x32 float matrix multiplication with a realistic accelerator
// interface (m_axi to DDR + s_axilite control), following Prof. Huang's
// vecadd_buffer example. Matrices are stored flattened: A[i][k] -> a[i*N + k].
#ifndef GEMM_M_H
#define GEMM_M_H

#define N 32

void gemm(float a[N * N], float b[N * N], float c[N * N]);

#endif
