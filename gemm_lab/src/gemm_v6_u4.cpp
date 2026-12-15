// v6_u4: int, pipeline the product loop AND partially unroll it by 4.
//        Each pipelined iteration does 4 multiply-adds -> about N^3/4 cycles.
//        Needs 4 reads of A and 4 reads of B per cycle; each memory has 2 ports,
//        so A and B are split cyclically into 4/2 = 2 memories.
#include "gemm.h"

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]) {
#pragma HLS ARRAY_PARTITION variable=A cyclic factor=2 dim=2
#pragma HLS ARRAY_PARTITION variable=B cyclic factor=2 dim=1
row:
    for (int i = 0; i < N; ++i) {
    col:
        for (int j = 0; j < N; ++j) {
            DTYPE ABij = 0;
        product:
            for (int k = 0; k < N; ++k) {
#pragma HLS PIPELINE II=1
#pragma HLS UNROLL factor=4
                ABij += A[i][k] * B[k][j];
            }
            AB[i][j] = ABij;
        }
    }
}
