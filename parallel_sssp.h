#ifndef PARALLEL_SSSP_H
#define PARALLEL_SSSP_H

#include "graph.h"
#include "utils.h"
#include <stddef.h>
#include <stdbool.h>
#include <omp.h>

typedef struct {
    Graph* graph;
    double* distances;
    size_t* predecessors;
    bool* complete;
    size_t k;
    size_t t;
    size_t num_threads;
} ParallelSSSpSolver;

// ParallelSSSpSolver functions
ParallelSSSpSolver* parallel_sssp_new(Graph* graph, size_t num_threads);
void parallel_sssp_free(ParallelSSSpSolver* solver);
bool parallel_sssp_solve(ParallelSSSpSolver* solver, size_t source, size_t goal, double* distance_out, Vector* path_out);
void parallel_sssp_solve_all(ParallelSSSpSolver* solver, size_t source);

#endif // PARALLEL_SSSP_H