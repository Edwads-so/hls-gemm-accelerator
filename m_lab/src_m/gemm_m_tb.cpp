// Testbench for the m-series (float, flattened 32x32 matrices)
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "gemm_m.h"

int main() {
    static float a[N * N], b[N * N], c[N * N], ref[N * N];

    srand(1);
    for (int i = 0; i < N * N; i++) {
        a[i] = 2.0f * rand() / (float)RAND_MAX - 1.0f;   // [-1, 1]
        b[i] = 2.0f * rand() / (float)RAND_MAX - 1.0f;
        c[i] = 0;
    }

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            float s = 0;
            for (int k = 0; k < N; k++) s += a[i * N + k] * b[k * N + j];
            ref[i * N + j] = s;
        }

    gemm(a, b, c);

    int err = 0;
    float max_diff = 0;
    for (int i = 0; i < N * N; i++) {
        float diff = fabs(c[i] - ref[i]);
        if (diff > max_diff) max_diff = diff;
        if (diff > 1e-4f) err++;
    }

    printf("max abs difference = %g\n", max_diff);
    if (err) printf("FAIL: %d mismatches\n", err);
    else     printf("PASS\n");
    return err;
}
