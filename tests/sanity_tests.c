#include "../duan_mao.h"
#include "graph_loader.h"
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <math.h>
#include "../duan_mao.h"
#include "graph_loader.h"
#include <stdio.h>
#include <assert.h>

// Simple Dijkstra implementation for reference
double dijkstra_reference(Graph* graph, size_t source, size_t goal) {
    double* distances = malloc(graph->vertices * sizeof(double));
    if (!distances) return INFINITY;

    for (size_t i = 0; i < graph->vertices; ++i) {
        distances[i] = INFINITY;
    }
    distances[source] = 0.0;

    PriorityQueue* pq = pq_new(graph->vertices);
    pq_push(pq, source, 0.0);

    while (!pq_empty(pq)) {
        VertexDistance vd = pq_pop(pq);
        if (vd.vertex == goal) {
            double result = vd.distance;
            pq_free(pq);
            free(distances);
            return result;
        }
        if (vd.distance > distances[vd.vertex]) continue;

        for (size_t i = 0; i < graph->edge_counts[vd.vertex]; ++i) {
            Edge* edge = &graph->edges[vd.vertex][i];
            double new_dist = vd.distance + edge->weight;
            if (new_dist < distances[edge->to]) {
                distances[edge->to] = new_dist;
                pq_push(pq, edge->to, new_dist);
            }
        }
    }

    pq_free(pq);
    free(distances);
    return INFINITY;
}

void test_sanity_with_reference() {
    Graph* graph = read_dimacs_graph("tests/test_data/Rome99");
    if (!graph) {
        printf("Failed to load graph\n");
        return;
    }

    size_t source = 0; // 1-based in DIMACS is 0 in 0-based
    size_t goal = 3352; // 3353 - 1

    // Reference Dijkstra result
    double ref_dist = dijkstra_reference(graph, source, goal);

    // Duan-Mao result
    DuanMaoSolver* solver = dms_new(graph);
    if (!solver) {
        printf("Failed to create solver\n");
        graph_free(graph);
        return;
    }

    double dm_dist;
    Vector* path = vector_new(10);
    bool dm_result = dms_solve(solver, source, goal, &dm_dist, path);

    printf("Reference Dijkstra distance: %.6f\n", ref_dist);
    printf("Duan-Mao distance: %.6f\n", dm_dist);

    // Check path existence
    bool has_path_ref = ref_dist < INFINITY;
    bool has_path_dm = dm_result;

    assert(has_path_ref == has_path_dm);

    if (has_path_ref) {
        // For small differences due to floating point
        double diff = fabs(ref_dist - dm_dist);
        assert(diff < 1e-6); // Allow small floating point differences
    }

    printf("✅ Sanity test passed: algorithms agree on distance and path existence!\n");

    vector_free(path);
    dms_free(solver);
    graph_free(graph);
}

int main() {
    test_sanity_with_reference();
    printf("All sanity tests passed!\n");
    return 0;
}