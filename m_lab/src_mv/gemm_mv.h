// m6-m8: wide-bus versions. Each AXI beat carries VEC = 16 floats (512 bits).
// Matrices in DDR are row-major and packed 16 floats per vector:
//   element p (= row*N + col) lives in vec[p / VEC][p % VEC].
// Compile flags (set per config in run_mv.tcl, for design AND testbench):
//   -DTRANSPOSE_A : DDR holds A transposed (aT[k][i] = A[i][k])      (m8)
//   -DA_SCALAR    : port a is a plain float array, not wide vectors   (m8n)
#ifndef GEMM_MV_H
#define GEMM_MV_H

#include "hls_vector.h"

#define N 32
#define VEC 16                      // floats per AXI beat (16 x 32 bit = 512 bit)
#define NV (N * N / VEC)            // vectors per matrix = 64

typedef hls::vector<float, VEC> vec_t;

#ifdef A_SCALAR
void gemm(float a[N * N], vec_t b[NV], vec_t c[NV]);
#else
void gemm(vec_t a[NV], vec_t b[NV], vec_t c[NV]);
#endif

#endif
