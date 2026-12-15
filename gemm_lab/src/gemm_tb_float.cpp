// Testbench for the float versions
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "gemm_float.h"

int main() {
    static DTYPE A[N][N], B[N][N], AB[N][N], ref[N][N];

    srand(1);
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            // rand() / (float)RAND_MAX is in [0, 1]; scale and shift to [-1, 1]
            A[i][j] = 2.0f * rand() / (float)RAND_MAX - 1.0f;
            B[i][j] = 2.0f * rand() / (float)RAND_MAX - 1.0f;
        }

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            DTYPE s = 0;
            for (int k = 0; k < N; k++) s += A[i][k] * B[k][j];
            ref[i][j] = s;
        }

    gemm(A, B, AB);

    int err = 0;
    float max_diff = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            float diff = fabs(AB[i][j] - ref[i][j]);
            if (diff > max_diff) max_diff = diff;
            if (diff > 1e-4f) err++;
        }

    printf("max abs difference = %g\n", max_diff);
    if (err) printf("FAIL: %d mismatches\n", err);
    else     printf("PASS\n");
    return err;
}
