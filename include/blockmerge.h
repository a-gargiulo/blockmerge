#ifndef BLOCKMERGE_H
#define BLOCKMERGE_H

#include <stddef.h>

typedef struct {
    double *x, *y, *z;
    double *vars;
} Nodal;

typedef struct {
    // double *x, *y, *z;
    double *vars;
} CellCentered;

typedef struct {
    Nodal *nodes;
    CellCentered *cells;
    size_t n_nodes, n_cells;
    size_t I, J, K;  // dimensions
} Block;

typedef struct {
    Block *blocks;
    size_t n_blocks;
    size_t I_g, J_g, K_g;
} Mesh;

Block *read_block(const char* mesh_file);

#ifdef BLOCKMERGE_IMPLEMENTATION 

Block *read_block(const char* mesh_file) {




    return NULL;
}


#endif // BLOCKMERGE_IMPLEMENTATION

#endif // BLOCKMERGE_H
