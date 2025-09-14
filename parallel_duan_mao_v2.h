#ifndef PARALLEL_DUAN_MAO_V2_H
#define PARALLEL_DUAN_MAO_V2_H

#include "graph.h"
#include "utils.h"
#include <stddef.h>
#include <stdbool.h>
#include <omp.h>

typedef struct {
    Vector* batch_blocks;
    Vector* sorted_blocks;
    size_t block_size;
    double bound;
} EfficientDataStructureV2;

typedef struct {
    Graph* graph;
    double* distances;
    size_t* predecessors;
    bool* complete;
    size_t k;
    size_t t;
} ParDuanMaoSolverV2;

// EfficientDataStructureV2 functions
EfficientDataStructureV2* eds_v2_new(size_t block_size, double bound);
void eds_v2_free(EfficientDataStructureV2* eds);
void eds_v2_insert(EfficientDataStructureV2* eds, size_t vertex, double distance);
void eds_v2_batch_prepend(EfficientDataStructureV2* eds, Vector* items);
void eds_v2_pull(EfficientDataStructureV2* eds, double* bound_out, Vector* result);
bool eds_v2_is_empty(const EfficientDataStructureV2* eds);

// ParDuanMaoSolverV2 functions
ParDuanMaoSolverV2* par_duan_mao_v2_new(Graph* graph);
void par_duan_mao_v2_free(ParDuanMaoSolverV2* solver);
bool par_duan_mao_v2_solve(ParDuanMaoSolverV2* solver, size_t source, size_t goal, double* distance_out, Vector* path_out);

#endif // PARALLEL_DUAN_MAO_V2_H