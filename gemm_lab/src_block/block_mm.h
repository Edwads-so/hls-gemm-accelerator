// Header for block matrix multiplication (book Fig 7.4, adapted).
// SIZE and BLOCK_SIZE can be overridden from run_block.tcl with
// -DSIZE_VAL=.. -DBS_VAL=.. (applied to both the design and the testbench).
#ifndef BLOCK_MM_H
#define BLOCK_MM_H

#include "hls_stream.h"

#ifndef SIZE_VAL
#define SIZE_VAL 32
#endif
#ifndef BS_VAL
#define BS_VAL 4
#endif

typedef int DTYPE;
const int SIZE = SIZE_VAL;          // matrices are SIZE x SIZE
const int BLOCK_SIZE = BS_VAL;      // each call computes a BLOCK_SIZE x BLOCK_SIZE block of AB

// One stream element = BLOCK_SIZE numbers sent together
typedef struct {
    DTYPE a[BLOCK_SIZE];
} blockvec;

// One output block
typedef struct {
    DTYPE out[BLOCK_SIZE][BLOCK_SIZE];
} blockmat;

void blockmatmul(hls::stream<blockvec> &Arows, hls::stream<blockvec> &Bcols,
                 blockmat &ABpartial, int it);

#endif
