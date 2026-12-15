#ifndef GEMM_H
#define GEMM_H

// Square matrices: A is N x N, B is N x N, AB is N x N
// (book Fig 7.1 uses N x M times M x P; here N = M = P)
#define N 32

typedef int DTYPE;

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]);

#endif
