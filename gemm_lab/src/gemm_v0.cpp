// v0: baseline, no optimization (all loops explicitly NOT pipelined)
#include "gemm.h"

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]) {
row:
    for (int i = 0; i < N; ++i) {
#pragma HLS PIPELINE off
    col:
        for (int j = 0; j < N; ++j) {
#pragma HLS PIPELINE off
            DTYPE ABij = 0;
        product:
            for (int k = 0; k < N; ++k) {
#pragma HLS PIPELINE off
                ABij += A[i][k] * B[k][j];
            }
            AB[i][j] = ABij;
        }
    }
}
