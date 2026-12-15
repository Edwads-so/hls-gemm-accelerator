// v7d: pipeline the OUTER loop (k) of partialsum -> i and j unrolled,
//      BLOCK_SIZE x BLOCK_SIZE multiply-adds per cycle (one outer product per cycle).
//      Each cycle reads A[0..BS-1][k] -> partition local A along dim 1.
//      Each cycle updates all of AB    -> partition AB completely (dim 0 = all dims).
//      loadA is also pipelined one level higher so it writes a whole column per cycle.
#include "block_mm.h"

void blockmatmul(hls::stream<blockvec> &Arows, hls::stream<blockvec> &Bcols,
                 blockmat &ABpartial, int it) {
    int counter = it % (SIZE / BLOCK_SIZE);
    static DTYPE A[BLOCK_SIZE][SIZE];
#pragma HLS ARRAY_PARTITION variable=A complete dim=1

    if (counter == 0) {
    loadA:
        for (int i = 0; i < SIZE; i++) {
#pragma HLS PIPELINE II=1
            blockvec tempA = Arows.read();
            for (int j = 0; j < BLOCK_SIZE; j++) {
                A[j][i] = tempA.a[j];
            }
        }
    }

    DTYPE AB[BLOCK_SIZE][BLOCK_SIZE] = {0};
#pragma HLS ARRAY_PARTITION variable=AB complete dim=0
partialsum:
    for (int k = 0; k < SIZE; k++) {
#pragma HLS PIPELINE II=1
        blockvec tempB = Bcols.read();
        for (int i = 0; i < BLOCK_SIZE; i++) {
            for (int j = 0; j < BLOCK_SIZE; j++) {
                AB[i][j] = AB[i][j] + A[i][k] * tempB.a[j];
            }
        }
    }

writeoutput:
    for (int i = 0; i < BLOCK_SIZE; i++) {
#pragma HLS PIPELINE II=1
        for (int j = 0; j < BLOCK_SIZE; j++) {
            ABpartial.out[i][j] = AB[i][j];
        }
    }
}
