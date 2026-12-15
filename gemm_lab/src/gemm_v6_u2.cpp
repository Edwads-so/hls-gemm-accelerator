// v6_u2: int, pipeline the product loop AND partially unroll it by 2.
//        Each pipelined iteration does 2 multiply-adds -> about N^3/2 cycles.
//        Needs 2 reads of A and 2 reads of B per cycle; each memory has 2 ports,
//        so no partitioning is needed.
#include "gemm.h"

void gemm(DTYPE A[N][N], DTYPE B[N][N], DTYPE AB[N][N]) {
    // UF=2 needs only 2 reads per array per cycle: the 2 memory ports are enough, no partition
row:
    for (int i = 0; i < N; ++i) {
    col:
        for (int j = 0; j < N; ++j) {
            DTYPE ABij = 0;
        product:
            for (int k = 0; k < N; ++k) {
#pragma HLS PIPELINE II=1
#pragma HLS UNROLL factor=2
                ABij += A[i][k] * B[k][j];
            }
            AB[i][j] = ABij;
        }
    }
}
