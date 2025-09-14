#include "duan_mao.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "duan_mao.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// EfficientDataStructure implementation
EfficientDataStructure* eds_new(size_t block_size, double bound) {
    EfficientDataStructure* eds = malloc(sizeof(EfficientDataStructure));
    if (!eds) return NULL;
    eds->batch_blocks = vector_new(16);
    eds->sorted_blocks = vector_new(16);
    eds->block_size = block_size;
    eds->bound = bound;
    return eds;
}

void eds_free(EfficientDataStructure* eds) {
    if (!eds) return;
    vector_free(eds->batch_blocks);
    vector_free(eds->sorted_blocks);
    free(eds);
}

void eds_insert(EfficientDataStructure* eds, size_t vertex, double distance) {
    if (distance >= eds->bound) return;
    if (eds->sorted_blocks->size == 0 || eds->sorted_blocks->data[eds->sorted_blocks->size - 1] >= eds->block_size) {
        vector_push(eds->sorted_blocks, 0); // placeholder for new block
    }
    // Store vertex and distance properly
    vector_push(eds->batch_blocks, vertex);
    union { double d; size_t s; } u = { .d = distance };
    vector_push(eds->batch_blocks, u.s);
}

void eds_batch_prepend(EfficientDataStructure* eds, Vector* items) {
    if (!items || items->size == 0) return;
    // Prepend to batch_blocks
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

void eds_pull(EfficientDataStructure* eds, double* bound_out, Vector* result) {
    if (eds->batch_blocks->size > 0) {
        // Simple: take first block
        size_t count = eds->batch_blocks->size / 2;
        double min_dist = INFINITY;
        for (size_t i = 0; i < count && result->size < eds->block_size; ++i) {
            size_t vertex = eds->batch_blocks->data[i * 2];
            union { double d; size_t s; } u = { .s = eds->batch_blocks->data[i * 2 + 1] };
            vector_push(result, vertex);
            if (u.d < min_dist) min_dist = u.d;
        }
        *bound_out = min_dist < eds->bound ? min_dist : eds->bound;
        vector_clear(eds->batch_blocks);
    } else {
        *bound_out = eds->bound;
    }
}

bool eds_is_empty(const EfficientDataStructure* eds) {
    return eds->batch_blocks->size == 0 && eds->sorted_blocks->size == 0;
}

// DuanMaoSolver implementation
DuanMaoSolver* dms_new(Graph* graph) {
    DuanMaoSolver* dms = malloc(sizeof(DuanMaoSolver));
    if (!dms) return NULL;
    dms->graph = graph;
    dms->distances = malloc(graph->vertices * sizeof(double));
    dms->predecessors = malloc(graph->vertices * sizeof(size_t));
    dms->complete = bitset_new(graph->vertices);
    if (!dms->distances || !dms->predecessors || !dms->complete) {
        free(dms->distances);
        free(dms->predecessors);
        bitset_free(dms->complete);
        free(dms);
        return NULL;
    }
    size_t n = graph->vertices;
    dms->k = (size_t)(pow(log(n), 1.0/3.0) * 2.0);
    dms->t = (size_t)pow(log(n), 2.0/3.0);
    if (dms->k < 3) dms->k = 3;
    if (dms->t < 2) dms->t = 2;
    return dms;
}

void dms_free(DuanMaoSolver* dms) {
    if (!dms) return;
    free(dms->distances);
    free(dms->predecessors);
    bitset_free(dms->complete);
    free(dms);
}

bool dms_solve(DuanMaoSolver* dms, size_t source, size_t goal, double* distance_out, Vector* path_out) {
    if (dms->graph->vertices < 50000 || graph_edge_count(dms->graph) < 200000 || dms->graph->vertices > 1000000) {
        return dms_dijkstra_fallback(dms, source, goal, distance_out, path_out);
    }
    dms_reset_state(dms);
    dms->distances[source] = 0.0;
    size_t max_level = (size_t)(log(dms->graph->vertices) / dms->t) + 1;
    Vector* frontier = vector_new(1);
    vector_push(frontier, source);
    double bound_out;
    Vector* result = vector_new(16);
    dms_bmssp2(dms, max_level, INFINITY, frontier, goal, &bound_out, result);
    vector_free(frontier);
    vector_free(result);
    if (dms->distances[goal] == INFINITY) {
        return false;
    }
    *distance_out = dms->distances[goal];
    dms_reconstruct_path(dms, source, goal, path_out);
    return true;
}

void dms_solve_all(DuanMaoSolver* dms, size_t source) {
    // Simplified: just call solve with dummy goal
    double dummy;
    Vector* dummy_path = vector_new(1);
    dms_solve(dms, source, 0, &dummy, dummy_path);
    vector_free(dummy_path);
}

void dms_reset_state(DuanMaoSolver* dms) {
    for (size_t i = 0; i < dms->graph->vertices; ++i) {
        dms->distances[i] = INFINITY;
        dms->predecessors[i] = (size_t)-1;
        bitset_unset(dms->complete, i);
    }
}

bool dms_dijkstra_fallback(DuanMaoSolver* dms, size_t source, size_t goal, double* distance_out, Vector* path_out) {
    dms_reset_state(dms);
    dms->distances[source] = 0.0;
    PriorityQueue* heap = pq_new(16);
    pq_push(heap, source, 0.0);
    while (!pq_empty(heap)) {
        VertexDistance vd = pq_pop(heap);
        if (vd.distance > dms->distances[vd.vertex]) continue;
        if (vd.vertex == goal) {
            *distance_out = vd.distance;
            dms_reconstruct_path(dms, source, goal, path_out);
            pq_free(heap);
            return true;
        }
        for (size_t i = 0; i < dms->graph->edge_counts[vd.vertex]; ++i) {
            Edge* edge = &dms->graph->edges[vd.vertex][i];
            double new_dist = vd.distance + edge->weight;
            if (new_dist < dms->distances[edge->to]) {
                dms->distances[edge->to] = new_dist;
                dms->predecessors[edge->to] = vd.vertex;
                pq_push(heap, edge->to, new_dist);
            }
        }
    }
    pq_free(heap);
    return false;
}

void dms_bmssp2(DuanMaoSolver* dms, size_t level, double bound, Vector* pivots, size_t goal, double* bound_out, Vector* result_out) {
    if (level == 0) {
        dms_base_case2(dms, bound, pivots, goal, bound_out, result_out);
        return;
    }
    if (goal != (size_t)-1 && bitset_get(dms->complete, goal)) {
        *bound_out = bound;
        return;
    }
    Vector* working_set = vector_new(16);
    dms_find_pivots2(dms, bound, pivots, pivots, working_set); // reuse pivots
    if (working_set->size > dms->k * pivots->size) {
        *bound_out = bound;
        for (size_t i = 0; i < working_set->size; ++i) {
            vector_push(result_out, working_set->data[i]);
        }
        vector_free(working_set);
        return;
    }
    EfficientDataStructure* eds = eds_new(1 << ((level - 1) * dms->t < 20 ? (level - 1) * dms->t : 20), bound);
    for (size_t i = 0; i < pivots->size; ++i) {
        size_t p = pivots->data[i];
        if (dms->distances[p] != INFINITY) {
            eds_insert(eds, p, dms->distances[p]);
        }
    }
    double current_bound = INFINITY;
    for (size_t i = 0; i < pivots->size; ++i) {
        size_t p = pivots->data[i];
        if (dms->distances[p] < current_bound) current_bound = dms->distances[p];
    }
    size_t max_result_size = dms->k * (1 << (level * dms->t < 20 ? level * dms->t : 20));
    while (result_out->size < max_result_size && !eds_is_empty(eds)) {
        if (goal != (size_t)-1 && bitset_get(dms->complete, goal)) break;
        double subset_bound;
        Vector* subset = vector_new(16);
        eds_pull(eds, &subset_bound, subset);
        if (subset->size == 0) break;
        double sub_bound;
        Vector* sub_result = vector_new(16);
        dms_bmssp2(dms, level - 1, subset_bound, subset, goal, &sub_bound, sub_result);
        for (size_t i = 0; i < sub_result->size; ++i) {
            vector_push(result_out, sub_result->data[i]);
        }
        dms_edge_relaxation2(dms, sub_result, subset_bound, bound, eds);
        current_bound = fmin(current_bound, sub_bound);
        vector_free(subset);
        vector_free(sub_result);
    }
    *bound_out = current_bound;
    vector_free(working_set);
    eds_free(eds);
}

void dms_base_case2(DuanMaoSolver* dms, double bound, Vector* frontier, size_t goal, double* bound_out, Vector* result_out) {
    if (frontier->size == 0) {
        *bound_out = bound;
        return;
    }
    PriorityQueue* heap = pq_new(16);
    for (size_t i = 0; i < frontier->size; ++i) {
        size_t start = frontier->data[i];
        bitset_set(dms->complete, start);
        if (dms->distances[start] < bound) {
            pq_push(heap, start, dms->distances[start]);
        }
    }
    size_t processed = 0;
    size_t limit = (dms->k + frontier->size) * 1000; // arbitrary
    while (!pq_empty(heap)) {
        VertexDistance vd = pq_pop(heap);
        if (vd.distance > dms->distances[vd.vertex]) continue;
        if (goal != (size_t)-1 && vd.vertex == goal) {
            vector_push(result_out, vd.vertex);
            break;
        }
        vector_push(result_out, vd.vertex);
        processed++;
        if (processed > limit) break;
        for (size_t i = 0; i < dms->graph->edge_counts[vd.vertex]; ++i) {
            Edge* edge = &dms->graph->edges[vd.vertex][i];
            double new_dist = vd.distance + edge->weight;
            if (new_dist < dms->distances[edge->to] && new_dist < bound) {
                dms->distances[edge->to] = new_dist;
                dms->predecessors[edge->to] = vd.vertex;
                pq_push(heap, edge->to, new_dist);
            }
        }
    }
    *bound_out = bound;
    pq_free(heap);
}

void dms_find_pivots2(DuanMaoSolver* dms, double bound, const Vector* frontier, Vector* pivots_out, Vector* working_set_out) {
    for (size_t i = 0; i < frontier->size; ++i) {
        vector_push(working_set_out, frontier->data[i]);
    }
    Vector* current_layer = vector_new(frontier->size * 4);
    for (size_t i = 0; i < frontier->size; ++i) {
        vector_push(current_layer, frontier->data[i]);
    }
    for (size_t iter = 0; iter < dms->k; ++iter) {
        Vector* next_layer = vector_new(current_layer->size * 2);
        for (size_t i = 0; i < current_layer->size; ++i) {
            size_t u = current_layer->data[i];
            for (size_t j = 0; j < dms->graph->edge_counts[u]; ++j) {
                Edge* edge = &dms->graph->edges[u][j];
                double new_dist = dms->distances[u] + edge->weight;
                if (new_dist < dms->distances[edge->to] && new_dist < bound) {
                    dms->distances[edge->to] = new_dist;
                    dms->predecessors[edge->to] = u;
                    if (!vector_contains(working_set_out, edge->to)) {
                        vector_push(working_set_out, edge->to);
                        vector_push(next_layer, edge->to);
                    }
                }
            }
        }
        vector_free(current_layer);
        current_layer = next_layer;
        if (current_layer->size == 0) break;
        if (working_set_out->size > dms->k * frontier->size) {
            vector_free(current_layer);
            return;
        }
    }
    vector_free(current_layer);
    // Simplified: no subtree size calculation, just use frontier
    for (size_t i = 0; i < frontier->size; ++i) {
        vector_push(pivots_out, frontier->data[i]);
    }
}

void dms_edge_relaxation2(DuanMaoSolver* dms, const Vector* completed_vertices, double lower_bound, double upper_bound, EfficientDataStructure* eds) {
    Vector* batch = vector_new(completed_vertices->size * 2);
    for (size_t i = 0; i < completed_vertices->size; ++i) {
        size_t u = completed_vertices->data[i];
        bitset_set(dms->complete, u);
        for (size_t j = 0; j < dms->graph->edge_counts[u]; ++j) {
            Edge* edge = &dms->graph->edges[u][j];
            double new_dist = dms->distances[u] + edge->weight;
            if (new_dist < dms->distances[edge->to]) {
                dms->distances[edge->to] = new_dist;
                dms->predecessors[edge->to] = u;
                if (new_dist >= lower_bound && new_dist < upper_bound) {
                    eds_insert(eds, edge->to, new_dist);
                } else if (new_dist < lower_bound) {
                    vector_push(batch, edge->to);
                    union { double d; size_t s; } u_dist = { .d = new_dist };
                    vector_push(batch, u_dist.s);
                }
            }
        }
    }
    eds_batch_prepend(eds, batch);
    vector_free(batch);
}

void dms_reconstruct_path(const DuanMaoSolver* dms, size_t source, size_t goal, Vector* path) {
    vector_clear(path);
    size_t current = goal;
    while (current != source) {
        vector_push(path, current);
        if (dms->predecessors[current] == (size_t)-1) {
            vector_clear(path);
            return;
        }
        current = dms->predecessors[current];
    }
    vector_push(path, source);
    // Reverse path
    for (size_t i = 0; i < path->size / 2; ++i) {
        size_t temp = path->data[i];
        path->data[i] = path->data[path->size - 1 - i];
        path->data[path->size - 1 - i] = temp;
    }
}