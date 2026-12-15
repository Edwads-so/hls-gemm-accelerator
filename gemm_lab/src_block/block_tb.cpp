// Testbench for block matrix multiplication (book Fig 7.6 + 7.7, with fixes:
// static arrays, named streams, and a non-zero return value on failure).
#include <cstdio>
#include <cstdlib>
#include "block_mm.h"

void matmatmul_sw(DTYPE A[SIZE][SIZE], DTYPE B[SIZE][SIZE], DTYPE out[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++) {
            DTYPE sum = 0;
            for (int k = 0; k < SIZE; k++) sum += A[i][k] * B[k][j];
            out[i][j] = sum;
        }
}

int main() {
    static DTYPE A[SIZE][SIZE], B[SIZE][SIZE];
    static DTYPE matrix_swout[SIZE][SIZE], matrix_hwout[SIZE][SIZE];
    hls::stream<blockvec> strm_matrix1("strm_matrix1");   // carries A
    hls::stream<blockvec> strm_matrix2("strm_matrix2");   // carries B
    blockvec strm_matrix1_element, strm_matrix2_element;
    blockmat block_out;

    srand(1);
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++) {
            A[i][j] = rand() % 512;
            B[i][j] = rand() % 512;
            matrix_swout[i][j] = 0;
            matrix_hwout[i][j] = 0;
        }

    int it = 0;   // how many times blockmatmul has been called
    for (int row = 0; row < SIZE; row += BLOCK_SIZE) {        // which A row block
        for (int col = 0; col < SIZE; col += BLOCK_SIZE) {    // which B column block
            bool sendA = (it % (SIZE / BLOCK_SIZE) == 0);     // must match the design
            for (int k = 0; k < SIZE; k++) {
                for (int i = 0; i < BLOCK_SIZE; i++) {
                    if (sendA) strm_matrix1_element.a[i] = A[row + i][k];   // column k of the A block
                    strm_matrix2_element.a[i] = B[k][col + i];              // row k of the B block
                }
                if (sendA) strm_matrix1.write(strm_matrix1_element);
                strm_matrix2.write(strm_matrix2_element);
            }

            blockmatmul(strm_matrix1, strm_matrix2, block_out, it);

            for (int i = 0; i < BLOCK_SIZE; i++)
                for (int j = 0; j < BLOCK_SIZE; j++)
                    matrix_hwout[row + i][col + j] = block_out.out[i][j];
            it = it + 1;
        }
    }

    matmatmul_sw(A, B, matrix_swout);

    int err = 0;
    for (int i = 0; i < SIZE; i++)
        for (int j = 0; j < SIZE; j++)
            if (matrix_swout[i][j] != matrix_hwout[i][j]) err++;

    printf("blockmatmul was called %d times\n", it);
    if (err) printf("FAIL: %d mismatches\n", err);
    else     printf("PASS\n");
    return err;
}
