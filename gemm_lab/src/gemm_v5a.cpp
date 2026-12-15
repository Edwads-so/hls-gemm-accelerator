// v5a: float, pipeline product loop, L interleaved partial sums: part[k % L]
//      (no extra hints -- does the tool figure out the dependence by itself?)
#include "gemm_float.h"

#define L 8   // number of partial sums; should be >= float-add latency

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]) {
row:
    for (int i = 0; i < N; ++i) {
    col:
        for (int j = 0; j < N; ++j) {
            DTYPE part[L];
#pragma HLS ARRAY_PARTITION variable=part complete
        init:
            for (int l = 0; l < L; ++l) {
#pragma HLS UNROLL
                part[l] = 0;
            }
        product:
            for (int k = 0; k < N; ++k) {
#pragma HLS PIPELINE II=1
                part[k % L] += A[i][k] * B[k][j];
            }
            DTYPE s = 0;
        reduce:
            for (int l = 0; l < L; ++l) {
#pragma HLS UNROLL
                s += part[l];
            }
            AB[i][j] = s;
        }
    }
}
