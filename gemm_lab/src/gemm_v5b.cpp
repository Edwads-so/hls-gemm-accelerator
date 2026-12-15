// v5b: same as v5a + DEPENDENCE pragma telling the tool that
//      part[] is only reused every L iterations (dependence distance = L)
#include "gemm_float.h"

#define L 8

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
#pragma HLS DEPENDENCE variable=part type=inter direction=RAW dependent=true distance=8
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
