// v2: pipeline the col loop (product loop gets fully unrolled), NO array reshape
#include "gemm.h"

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]) {
row:
    for (int i = 0; i < N; ++i) {
    col:
        for (int j = 0; j < N; ++j) {
#pragma HLS PIPELINE II=1
            DTYPE ABij = 0;
        product:
            for (int k = 0; k < N; ++k) {
                ABij += A[i][k] * B[k][j];
            }
            AB[i][j] = ABij;
        }
    }
}
