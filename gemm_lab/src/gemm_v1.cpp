// v1: pipeline the innermost (product) loop -> 1 multiply-add unit
#include "gemm.h"

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]) {
row:
    for (int i = 0; i < N; ++i) {
    col:
        for (int j = 0; j < N; ++j) {
            DTYPE ABij = 0;
        product:
            for (int k = 0; k < N; ++k) {
#pragma HLS PIPELINE II=1
                ABij += A[i][k] * B[k][j];
            }
            AB[i][j] = ABij;
        }
    }
}
