#include "parallel_sssp.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <omp.h>

// Internal function prototypes
void parallel_sssp_sequential_fallback(ParallelSSSpSolver* solver, size_t source);
void parallel_sssp_sequential_bmssp(ParallelSSSpSolver* solver, size_t level, double bound, Vector* pivots);
void parallel_sssp_base_case(ParallelSSSpSolver* solver, double bound, Vector* frontier);
void parallel_sssp_complete_with_dijkstra(ParallelSSSpSolver* solver);

ParallelSSSpSolver* parallel_sssp_new(Graph* graph, size_t num_threads) {
    ParallelSSSpSolver* solver = malloc(sizeof(ParallelSSSpSolver));
    if (!solver) return NULL;

    solver->graph = graph;
    solver->num_threads = num_threads;

    size_t n = graph->vertices;
    solver->distances = malloc(n * sizeof(double));
    solver->predecessors = malloc(n * sizeof(size_t));
    solver->complete = malloc(n * sizeof(bool));

    if (!solver->distances || !solver->predecessors || !solver->complete) {
        free(solver->distances);
        free(solver->predecessors);
        free(solver->complete);
        free(solver);
        return NULL;
    }

    solver->k = (size_t)(pow(log(n), 1.0 / 3.0));
    solver->t = (size_t)pow(log(n), 2.0 / 3.0);
    if (solver->k < 3) solver->k = 3;
    if (solver->t < 2) solver->t = 2;

    return solver;
}

void parallel_sssp_free(ParallelSSSpSolver* solver) {
    if (!solver) return;
    free(solver->distances);
    free(solver->predecessors);
    free(solver->complete);
    free(solver);
}

bool parallel_sssp_solve(ParallelSSSpSolver* solver, size_t source, size_t goal, double* distance_out, Vector* path_out) {
    parallel_sssp_solve_all(solver, source);
    if (solver->distances[goal] == INFINITY) {
        return false;
    }
    *distance_out = solver->distances[goal];
    // Reconstruct path
    vector_clear(path_out);
    size_t current = goal;
    while (current != source) {
        vector_push(path_out, current);
        if (solver->predecessors[current] == (size_t)-1) {
            vector_clear(path_out);
            return false;
        }
        current = solver->predecessors[current];
    }
    vector_push(path_out, source);
    // Reverse
    for (size_t i = 0; i < path_out->size / 2; ++i) {
        size_t temp = path_out->data[i];
        path_out->data[i] = path_out->data[path_out->size - 1 - i];
        path_out->data[path_out->size - 1 - i] = temp;
    }
    return true;
}

void parallel_sssp_solve_all(ParallelSSSpSolver* solver, size_t source) {
    // Reset state
    #pragma omp parallel for num_threads(solver->num_threads)
    for (size_t i = 0; i < solver->graph->vertices; ++i) {
        solver->distances[i] = INFINITY;
        solver->predecessors[i] = (size_t)-1;
        solver->complete[i] = false;
    }

    solver->distances[source] = 0.0;

    // For small graphs, use sequential
    if (solver->graph->vertices <= 50) {
        parallel_sssp_sequential_fallback(solver, source);
        return;
    }

    size_t max_level = (size_t)(log(solver->graph->vertices) / solver->t) + 1;
    Vector* frontier = vector_new(1);
    vector_push(frontier, source);

    // Note: Simplified, not implementing full BMSsp with parallelism yet
    parallel_sssp_sequential_bmssp(solver, max_level, INFINITY, frontier);

    vector_free(frontier);

    // Complete with Dijkstra
    parallel_sssp_complete_with_dijkstra(solver);
}

// Placeholder for sequential fallback
void parallel_sssp_sequential_fallback(ParallelSSSpSolver* solver, size_t source) {
    PriorityQueue* heap = pq_new(16);
    pq_push(heap, source, 0.0);

    while (!pq_empty(heap)) {
        VertexDistance vd = pq_pop(heap);
        size_t u = vd.vertex;
        double dist = vd.distance;

        if (solver->complete[u]) continue;
        if (dist > solver->distances[u]) continue;

        solver->complete[u] = true;

        for (size_t i = 0; i < solver->graph->edge_counts[u]; ++i) {
            Edge* edge = &solver->graph->edges[u][i];
            size_t v = edge->to;
            double new_dist = dist + edge->weight;

            if (new_dist < solver->distances[v]) {
                solver->distances[v] = new_dist;
                solver->predecessors[v] = u;
                pq_push(heap, v, new_dist);
            }
        }
    }

    pq_free(heap);
}

// Simplified sequential BMSsp
void parallel_sssp_sequential_bmssp(ParallelSSSpSolver* solver, size_t level, double bound, Vector* pivots) {
    if (level == 0) {
        parallel_sssp_base_case(solver, bound, pivots);
        return;
    }

    // Simplified implementation
    for (size_t i = 0; i < pivots->size; ++i) {
        size_t pivot = pivots->data[i];
        if (solver->distances[pivot] != INFINITY) {
            // Relax edges
            for (size_t j = 0; j < solver->graph->edge_counts[pivot]; ++j) {
                Edge* edge = &solver->graph->edges[pivot][j];
                size_t v = edge->to;
                double new_dist = solver->distances[pivot] + edge->weight;
                if (new_dist < solver->distances[v] && new_dist < bound) {
                    solver->distances[v] = new_dist;
                    solver->predecessors[v] = pivot;
                }
            }
        }
    }
}

void parallel_sssp_base_case(ParallelSSSpSolver* solver, double bound, Vector* frontier) {
    if (frontier->size == 0) return;

    PriorityQueue* heap = pq_new(16);
    for (size_t i = 0; i < frontier->size; ++i) {
        size_t start = frontier->data[i];
        if (solver->distances[start] < bound) {
            pq_push(heap, start, solver->distances[start]);
        }
    }

    while (!pq_empty(heap)) {
        VertexDistance vd = pq_pop(heap);
        size_t u = vd.vertex;
        double dist = vd.distance;

        if (solver->complete[u]) continue;
        if (dist > solver->distances[u]) continue;

        solver->complete[u] = true;

        for (size_t i = 0; i < solver->graph->edge_counts[u]; ++i) {
            Edge* edge = &solver->graph->edges[u][i];
            size_t v = edge->to;
            double new_dist = dist + edge->weight;

            if (new_dist < bound && new_dist < solver->distances[v]) {
                solver->distances[v] = new_dist;
                solver->predecessors[v] = u;
                pq_push(heap, v, new_dist);
            }
        }
    }

    pq_free(heap);
}

void parallel_sssp_complete_with_dijkstra(ParallelSSSpSolver* solver) {
    PriorityQueue* heap = pq_new(16);

    for (size_t i = 0; i < solver->graph->vertices; ++i) {
        if (!solver->complete[i] && solver->distances[i] != INFINITY) {
            pq_push(heap, i, solver->distances[i]);
        }
    }

    while (!pq_empty(heap)) {
        VertexDistance vd = pq_pop(heap);
        size_t u = vd.vertex;
        double dist = vd.distance;

        if (solver->complete[u]) continue;
        if (dist > solver->distances[u]) continue;

        solver->complete[u] = true;

        for (size_t i = 0; i < solver->graph->edge_counts[u]; ++i) {
            Edge* edge = &solver->graph->edges[u][i];
            size_t v = edge->to;
            double new_dist = dist + edge->weight;

            if (new_dist < solver->distances[v]) {
                solver->distances[v] = new_dist;
                solver->predecessors[v] = u;
                if (!solver->complete[v]) {
                    pq_push(heap, v, new_dist);
                }
            }
        }
    }

    pq_free(heap);
}