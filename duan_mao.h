#ifndef DUAN_MAO_H
#define DUAN_MAO_H

#include "graph.h"
#include "utils.h"
#include <stddef.h>

typedef struct {
    Vector* batch_blocks;
    Vector* sorted_blocks;
    size_t block_size;
    double bound;
} EfficientDataStructure;

typedef struct {
    Graph* graph;
    double* distances;
    size_t* predecessors;
    BitSet* complete;
    size_t k;
    size_t t;
} DuanMaoSolver;

// EfficientDataStructure functions
EfficientDataStructure* eds_new(size_t block_size, double bound);
void eds_free(EfficientDataStructure* eds);
void eds_insert(EfficientDataStructure* eds, size_t vertex, double distance);
void eds_batch_prepend(EfficientDataStructure* eds, Vector* items);
void eds_pull(EfficientDataStructure* eds, double* bound_out, Vector* result);
bool eds_is_empty(const EfficientDataStructure* eds);

// DuanMaoSolver functions
DuanMaoSolver* dms_new(Graph* graph);
void dms_free(DuanMaoSolver* dms);
bool dms_solve(DuanMaoSolver* dms, size_t source, size_t goal, double* distance_out, Vector* path_out);
void dms_solve_all(DuanMaoSolver* dms, size_t source);

// Internal functions
void dms_reset_state(DuanMaoSolver* dms);
bool dms_dijkstra_fallback(DuanMaoSolver* dms, size_t source, size_t goal, double* distance_out, Vector* path_out);
void dms_bmssp2(DuanMaoSolver* dms, size_t level, double bound, Vector* pivots, size_t goal, double* bound_out, Vector* result_out);
void dms_base_case2(DuanMaoSolver* dms, double bound, Vector* frontier, size_t goal, double* bound_out, Vector* result_out);
void dms_find_pivots2(DuanMaoSolver* dms, double bound, const Vector* frontier, Vector* pivots_out, Vector* working_set_out);
void dms_edge_relaxation2(DuanMaoSolver* dms, const Vector* completed_vertices, double lower_bound, double upper_bound, EfficientDataStructure* eds);
void dms_reconstruct_path(const DuanMaoSolver* dms, size_t source, size_t goal, Vector* path);

#endif // DUAN_MAO_H