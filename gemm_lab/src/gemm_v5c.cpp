// v5c: float, loop interchange (i, k, j order).
//      The pipelined inner loop runs over j, so consecutive iterations
//      update DIFFERENT accumulators acc[j]; the same acc[j] is updated
//      again only N = 32 iterations later -> no tight recurrence.
#include "gemm_float.h"

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]) {
row:
    for (int i = 0; i < N; ++i) {
        DTYPE acc[N];
    init:
        for (int j = 0; j < N; ++j) {
#pragma HLS PIPELINE II=1
            acc[j] = 0;
        }
    kloop:
        for (int k = 0; k < N; ++k) {
        jloop:
            for (int j = 0; j < N; ++j) {
#pragma HLS PIPELINE II=1
                acc[j] += A[i][k] * B[k][j];
            }
        }
    write:
        for (int j = 0; j < N; ++j) {
#pragma HLS PIPELINE II=1
            AB[i][j] = acc[j];
        }
    }
}
