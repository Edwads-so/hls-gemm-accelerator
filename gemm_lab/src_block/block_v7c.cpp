// v7c: pipeline the MIDDLE loop (i) of partialsum -> j unrolled,
//      BLOCK_SIZE multiply-adds per cycle.
//      Each cycle touches AB[i][0..BS-1] -> partition AB along dim 2.
#include "block_mm.h"

void blockmatmul(hls::stream<blockvec> &Arows, hls::stream<blockvec> &Bcols,
                 blockmat &ABpartial, int it) {
    int counter = it % (SIZE / BLOCK_SIZE);
    static DTYPE A[BLOCK_SIZE][SIZE];

    if (counter == 0) {
    loadA:
        for (int i = 0; i < SIZE; i++) {
            blockvec tempA = Arows.read();
            for (int j = 0; j < BLOCK_SIZE; j++) {
#pragma HLS PIPELINE II=1
                A[j][i] = tempA.a[j];
            }
        }
    }

    DTYPE AB[BLOCK_SIZE][BLOCK_SIZE] = {0};
#pragma HLS ARRAY_PARTITION variable=AB complete dim=2
partialsum:
    for (int k = 0; k < SIZE; k++) {
        blockvec tempB = Bcols.read();
        for (int i = 0; i < BLOCK_SIZE; i++) {
#pragma HLS PIPELINE II=1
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
