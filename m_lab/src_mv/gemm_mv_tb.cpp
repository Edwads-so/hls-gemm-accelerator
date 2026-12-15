// Testbench for m6-m8n: builds A and B, packs them into 16-float vectors the
// way each version expects (A transposed for m8, A as plain floats for m8n),
// runs gemm, unpacks C and compares with a software reference.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "gemm_mv.h"

int main() {
    static float A[N][N], B[N][N], C[N][N], ref[N][N];
    static vec_t vb[NV], vc[NV];
#ifdef A_SCALAR
    static float fa[N * N];
#else
    static vec_t va[NV];
#endif

    srand(1);
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            A[i][j] = 2.0f * rand() / (float)RAND_MAX - 1.0f;   // [-1, 1]
            B[i][j] = 2.0f * rand() / (float)RAND_MAX - 1.0f;
        }

    // pack A
    for (int r = 0; r < N; r++)
        for (int col = 0; col < N; col++) {
            int p = r * N + col;                 // position in DDR
#ifdef TRANSPOSE_A
            float val = A[col][r];               // DDR row r = column r of A
#else
            float val = A[r][col];
#endif
#ifdef A_SCALAR
            fa[p] = val;
#else
            va[p / VEC][p % VEC] = val;
#endif
        }
    // pack B (always row-major)
    for (int r = 0; r < N; r++)
        for (int col = 0; col < N; col++) {
            int p = r * N + col;
            vb[p / VEC][p % VEC] = B[r][col];
        }

    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            float s = 0;
            for (int k = 0; k < N; k++) s += A[i][k] * B[k][j];
            ref[i][j] = s;
        }

#ifdef A_SCALAR
    gemm(fa, vb, vc);
#else
    gemm(va, vb, vc);
#endif

    // unpack C
    for (int r = 0; r < N; r++)
        for (int col = 0; col < N; col++) {
            int p = r * N + col;
            C[r][col] = vc[p / VEC][p % VEC];
        }

    int err = 0;
    float max_diff = 0;
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            float diff = fabs(C[i][j] - ref[i][j]);
            if (diff > max_diff) max_diff = diff;
            if (diff > 1e-4f) err++;
        }

    printf("max abs difference = %g\n", max_diff);
    if (err) printf("FAIL: %d mismatches\n", err);
    else     printf("PASS\n");
    return err;
}
