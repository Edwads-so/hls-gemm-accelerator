// Testbench: random matrices, compare gemm() against a software reference
#include <cstdio>
#include <cstdlib>
#include "gemm.h"

int main() {
    static DTYPE A[N][N], B[N][N], AB[N][N], ref[N][N];

    srand(1);
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            A[i][j] = rand() % 100 - 50;   // small integers in [-50, 49]
            B[i][j] = rand() % 100 - 50;
        }

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            DTYPE s = 0;
            for (int k = 0; k < N; k++) s += A[i][k] * B[k][j];
            ref[i][j] = s;
        }

    gemm(A, B, AB);

    int err = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (AB[i][j] != ref[i][j]) err++;

    if (err) printf("FAIL: %d mismatches\n", err);
    else     printf("PASS\n");
    return err;   // non-zero return makes csim/cosim report failure
}
