#ifndef GEMM_FLOAT_H
#define GEMM_FLOAT_H

#define N 32

typedef float DTYPE;

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]);

#endif
