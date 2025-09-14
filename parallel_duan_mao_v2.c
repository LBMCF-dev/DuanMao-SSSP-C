#include "parallel_duan_mao_v2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <omp.h>

// Internal function prototypes
bool par_duan_mao_v2_solve_duan_mao(ParDuanMaoSolverV2* solver, size_t source, size_t goal, double* distance_out, Vector* path_out);
bool par_duan_mao_v2_dijkstra_fallback(ParDuanMaoSolverV2* solver, size_t source, size_t goal, double* distance_out, Vector* path_out);
void par_duan_mao_v2_reset_state(ParDuanMaoSolverV2* solver);
void par_duan_mao_v2_bmssp2(ParDuanMaoSolverV2* solver, size_t level, double bound, Vector* pivots, size_t goal, double* bound_out, Vector* result_out);
void par_duan_mao_v2_base_case2(ParDuanMaoSolverV2* solver, double bound, Vector* frontier, size_t goal, double* bound_out, Vector* result_out);
void par_duan_mao_v2_find_pivots2(ParDuanMaoSolverV2* solver, double bound, Vector* frontier, Vector* working_set_out);
void par_duan_mao_v2_edge_relaxation2(ParDuanMaoSolverV2* solver, Vector* completed_vertices, double lower_bound, double upper_bound, EfficientDataStructureV2* eds);
void par_duan_mao_v2_reconstruct_path(ParDuanMaoSolverV2* solver, size_t source, size_t goal, Vector* path);

// EfficientDataStructureV2 implementation
EfficientDataStructureV2* eds_v2_new(size_t block_size, double bound) {
    EfficientDataStructureV2* eds = malloc(sizeof(EfficientDataStructureV2));
    if (!eds) return NULL;
    eds->batch_blocks = vector_new(16);
    eds->sorted_blocks = vector_new(16);
    eds->block_size = block_size;
    eds->bound = bound;
    return eds;
}

void eds_v2_free(EfficientDataStructureV2* eds) {
    if (!eds) return;
    vector_free(eds->batch_blocks);
    vector_free(eds->sorted_blocks);
    free(eds);
}

void eds_v2_insert(EfficientDataStructureV2* eds, size_t vertex, double distance) {
    if (distance >= eds->bound) return;
    if (eds->sorted_blocks->size == 0 || eds->sorted_blocks->data[eds->sorted_blocks->size - 1] >= eds->block_size) {
        vector_push(eds->sorted_blocks, 0);
    }
    vector_push(eds->batch_blocks, vertex);
    vector_push(eds->batch_blocks, (size_t)distance);
}

void eds_v2_batch_prepend(EfficientDataStructureV2* eds, Vector* items) {
    if (!items || items->size == 0) return;
    Vector* new_batch = vector_new(eds->batch_blocks->capacity + items->capacity);
    for (size_t i = 0; i < items->size; ++i) {
        vector_push(new_batch, items->data[i]);
    }
    for (size_t i = 0; i < eds->batch_blocks->size; ++i) {
        vector_push(new_batch, eds->batch_blocks->data[i]);
    }
    vector_free(eds->batch_blocks);
    eds->batch_blocks = new_batch;
}

void eds_v2_pull(EfficientDataStructureV2* eds, double* bound_out, Vector* result) {
    if (eds->batch_blocks->size > 0) {
        size_t count = eds->batch_blocks->size / 2;
        for (size_t i = 0; i < count && result->size < eds->block_size; ++i) {
            vector_push(result, eds->batch_blocks->data[i * 2]);
        }
        *bound_out = eds->bound;
        vector_clear(eds->batch_blocks);
    } else {
        *bound_out = eds->bound;
    }
}

bool eds_v2_is_empty(const EfficientDataStructureV2* eds) {
    return eds->batch_blocks->size == 0 && eds->sorted_blocks->size == 0;
}

// ParDuanMaoSolverV2 implementation
ParDuanMaoSolverV2* par_duan_mao_v2_new(Graph* graph) {
    ParDuanMaoSolverV2* solver = malloc(sizeof(ParDuanMaoSolverV2));
    if (!solver) return NULL;
    solver->graph = graph;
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
    solver->k = (size_t)(pow(log(n), 1.0 / 3.0) * 2.0);
    solver->t = (size_t)pow(log(n), 2.0 / 3.0);
    if (solver->k < 3) solver->k = 3;
    if (solver->t < 2) solver->t = 2;
    return solver;
}

void par_duan_mao_v2_free(ParDuanMaoSolverV2* solver) {
    if (!solver) return;
    free(solver->distances);
    free(solver->predecessors);
    free(solver->complete);
    free(solver);
}

bool par_duan_mao_v2_solve(ParDuanMaoSolverV2* solver, size_t source, size_t goal, double* distance_out, Vector* path_out) {
    printf("par_duan_mao_v2_solve called for source %zu goal %zu\n", source, goal);
    if (solver->graph->vertices < 50000 || graph_edge_count(solver->graph) < 200000) {
        return par_duan_mao_v2_dijkstra_fallback(solver, source, goal, distance_out, path_out);
    }
    return par_duan_mao_v2_solve_duan_mao(solver, source, goal, distance_out, path_out);
}

bool par_duan_mao_v2_solve_duan_mao(ParDuanMaoSolverV2* solver, size_t source, size_t goal, double* distance_out, Vector* path_out) {
    par_duan_mao_v2_reset_state(solver);
    solver->distances[source] = 0.0;

    size_t max_level = (size_t)(log(solver->graph->vertices) / solver->t) + 1;
    Vector* frontier = vector_new(1);
    vector_push(frontier, source);
    double bound_out;
    Vector* result = vector_new(16);
    par_duan_mao_v2_bmssp2(solver, max_level, INFINITY, frontier, goal, &bound_out, result);
    vector_free(frontier);
    vector_free(result);

    if (solver->distances[goal] == INFINITY) {
        return false;
    }
    *distance_out = solver->distances[goal];
    par_duan_mao_v2_reconstruct_path(solver, source, goal, path_out);
    return true;
}

bool par_duan_mao_v2_dijkstra_fallback(ParDuanMaoSolverV2* solver, size_t source, size_t goal, double* distance_out, Vector* path_out) {
    par_duan_mao_v2_reset_state(solver);
    solver->distances[source] = 0.0;

    PriorityQueue* heap = pq_new(16);
    pq_push(heap, source, 0.0);

    while (!pq_empty(heap)) {
        VertexDistance vd = pq_pop(heap);
        if (vd.distance > solver->distances[vd.vertex]) continue;
        if (vd.vertex == goal) {
            *distance_out = vd.distance;
            par_duan_mao_v2_reconstruct_path(solver, source, goal, path_out);
            pq_free(heap);
            return true;
        }

        #pragma omp parallel for
        for (size_t i = 0; i < solver->graph->edge_counts[vd.vertex]; ++i) {
            Edge* edge = &solver->graph->edges[vd.vertex][i];
            double new_dist = vd.distance + edge->weight;
            if (new_dist < solver->distances[edge->to]) {
                #pragma omp critical
                {
                    if (new_dist < solver->distances[edge->to]) {
                        solver->distances[edge->to] = new_dist;
                        solver->predecessors[edge->to] = vd.vertex;
                        pq_push(heap, edge->to, new_dist);
                    }
                }
            }
        }
    }
    pq_free(heap);
    return false;
}

void par_duan_mao_v2_reset_state(ParDuanMaoSolverV2* solver) {
    #pragma omp parallel for
    for (size_t i = 0; i < solver->graph->vertices; ++i) {
        solver->distances[i] = INFINITY;
        solver->predecessors[i] = (size_t)-1;
        solver->complete[i] = false;
    }
}

void par_duan_mao_v2_bmssp2(ParDuanMaoSolverV2* solver, size_t level, double bound, Vector* pivots, size_t goal, double* bound_out, Vector* result_out) {
    printf("bmssp2 start level %zu\n", level);
    if (level == 0) {
        par_duan_mao_v2_base_case2(solver, bound, pivots, goal, bound_out, result_out);
        return;
    }

    if (goal != (size_t)-1 && solver->complete[goal]) {
        *bound_out = bound;
        return;
    }

    Vector* working_set = vector_new(16);
    par_duan_mao_v2_find_pivots2(solver, bound, pivots, working_set);
    if (working_set->size > solver->k * pivots->size) {
        *bound_out = bound;
        for (size_t i = 0; i < working_set->size; ++i) {
            vector_push(result_out, working_set->data[i]);
        }
        vector_free(working_set);
        return;
    }

    EfficientDataStructureV2* eds = eds_v2_new(1 << ((level - 1) * solver->t < 20 ? (level - 1) * solver->t : 20), bound);
    for (size_t i = 0; i < pivots->size; ++i) {
        size_t p = pivots->data[i];
        if (solver->distances[p] != INFINITY) {
            eds_v2_insert(eds, p, solver->distances[p]);
        }
    }

    double current_bound = INFINITY;
    for (size_t i = 0; i < pivots->size; ++i) {
        size_t p = pivots->data[i];
        if (solver->distances[p] < current_bound) current_bound = solver->distances[p];
    }
    size_t max_result_size = solver->k * (1 << (level * solver->t < 20 ? level * solver->t : 20));

    while (result_out->size < max_result_size && !eds_v2_is_empty(eds)) {
        if (goal != (size_t)-1 && solver->complete[goal]) break;

        double subset_bound;
        Vector* subset = vector_new(16);
        eds_v2_pull(eds, &subset_bound, subset);
        if (subset->size == 0) break;

        double sub_bound;
        Vector* sub_result = vector_new(16);
        par_duan_mao_v2_bmssp2(solver, level - 1, subset_bound, subset, goal, &sub_bound, sub_result);
        for (size_t i = 0; i < sub_result->size; ++i) {
            vector_push(result_out, sub_result->data[i]);
        }
        par_duan_mao_v2_edge_relaxation2(solver, sub_result, subset_bound, bound, eds);
        current_bound = fmin(current_bound, sub_bound);
        vector_free(subset);
        vector_free(sub_result);
    }
    *bound_out = current_bound;
    vector_free(working_set);
    eds_v2_free(eds);
    printf("bmssp2 end\n");
}

void par_duan_mao_v2_base_case2(ParDuanMaoSolverV2* solver, double bound, Vector* frontier, size_t goal, double* bound_out, Vector* result_out) {
    if (frontier->size == 0) {
        *bound_out = bound;
        return;
    }

    PriorityQueue* heap = pq_new(16);
    for (size_t i = 0; i < frontier->size; ++i) {
        size_t start = frontier->data[i];
        solver->complete[start] = true;
        if (solver->distances[start] < bound) {
            pq_push(heap, start, solver->distances[start]);
        }
    }

    size_t processed = 0;
    size_t limit = (solver->k + frontier->size) * 1000;
    while (!pq_empty(heap)) {
        VertexDistance vd = pq_pop(heap);
        if (vd.distance > solver->distances[vd.vertex]) continue;
        if (goal != (size_t)-1 && vd.vertex == goal) {
            vector_push(result_out, vd.vertex);
            break;
        }
        vector_push(result_out, vd.vertex);
        processed++;
        if (processed > limit) break;

        #pragma omp parallel for
        for (size_t i = 0; i < solver->graph->edge_counts[vd.vertex]; ++i) {
            Edge* edge = &solver->graph->edges[vd.vertex][i];
            double new_dist = vd.distance + edge->weight;
            if (new_dist < solver->distances[edge->to] && new_dist < bound) {
                #pragma omp critical
                {
                    if (new_dist < solver->distances[edge->to]) {
                        solver->distances[edge->to] = new_dist;
                        solver->predecessors[edge->to] = vd.vertex;
                        pq_push(heap, edge->to, new_dist);
                    }
                }
            }
        }
    }
    *bound_out = bound;
    pq_free(heap);
}

void par_duan_mao_v2_find_pivots2(ParDuanMaoSolverV2* solver, double bound, Vector* frontier, Vector* working_set_out) {
    printf("find_pivots2 start, frontier size %zu\n", frontier->size);
    for (size_t i = 0; i < frontier->size; ++i) {
        vector_push(working_set_out, frontier->data[i]);
    }
    Vector* current_layer = vector_new(frontier->size * 4);
    for (size_t i = 0; i < frontier->size; ++i) {
        vector_push(current_layer, frontier->data[i]);
    }
    for (size_t iter = 0; iter < solver->k; ++iter) {
        Vector* next_layer = vector_new(current_layer->size * 2);
        #pragma omp parallel for
        for (size_t i = 0; i < current_layer->size; ++i) {
            size_t u = current_layer->data[i];
            for (size_t j = 0; j < solver->graph->edge_counts[u]; ++j) {
                Edge* edge = &solver->graph->edges[u][j];
                double new_dist = solver->distances[u] + edge->weight;
                if (new_dist < solver->distances[edge->to] && new_dist < bound) {
                    #pragma omp critical
                    {
                        if (new_dist < solver->distances[edge->to]) {
                            solver->distances[edge->to] = new_dist;
                            solver->predecessors[edge->to] = u;
                            if (!vector_contains(working_set_out, edge->to)) {
                                vector_push(working_set_out, edge->to);
                                vector_push(next_layer, edge->to);
                            }
                        }
                    }
                }
            }
        }
        vector_free(current_layer);
        current_layer = next_layer;
        if (current_layer->size == 0) break;
        if (working_set_out->size > solver->k * frontier->size) {
            vector_free(current_layer);
            return;
        }
    }
    vector_free(current_layer);
    // Simplified: use frontier as pivots
    for (size_t i = 0; i < frontier->size; ++i) {
        vector_push(frontier, frontier->data[i]);
    }
    printf("find_pivots2 end, working_set size %zu\n", working_set_out->size);
}

void par_duan_mao_v2_edge_relaxation2(ParDuanMaoSolverV2* solver, Vector* completed_vertices, double lower_bound, double upper_bound, EfficientDataStructureV2* eds) {
    Vector* batch = vector_new(completed_vertices->size * 2);
    #pragma omp parallel for
    for (size_t i = 0; i < completed_vertices->size; ++i) {
        size_t u = completed_vertices->data[i];
        solver->complete[u] = true;
        for (size_t j = 0; j < solver->graph->edge_counts[u]; ++j) {
            Edge* edge = &solver->graph->edges[u][j];
            double new_dist = solver->distances[u] + edge->weight;
            if (new_dist < solver->distances[edge->to]) {
                #pragma omp critical
                {
                    if (new_dist < solver->distances[edge->to]) {
                        solver->distances[edge->to] = new_dist;
                        solver->predecessors[edge->to] = u;
                        if (new_dist >= lower_bound && new_dist < upper_bound) {
                            eds_v2_insert(eds, edge->to, new_dist);
                        } else if (new_dist < lower_bound) {
                            vector_push(batch, edge->to);
                            vector_push(batch, (size_t)new_dist);
                        }
                    }
                }
            }
        }
    }
    eds_v2_batch_prepend(eds, batch);
    vector_free(batch);
}

void par_duan_mao_v2_reconstruct_path(ParDuanMaoSolverV2* solver, size_t source, size_t goal, Vector* path) {
    vector_clear(path);
    size_t current = goal;
    while (current != source) {
        vector_push(path, current);
        if (solver->predecessors[current] == (size_t)-1) {
            vector_clear(path);
            return;
        }
        current = solver->predecessors[current];
    }
    vector_push(path, source);
    for (size_t i = 0; i < path->size / 2; ++i) {
        size_t temp = path->data[i];
        path->data[i] = path->data[path->size - 1 - i];
        path->data[path->size - 1 - i] = temp;
    }
}