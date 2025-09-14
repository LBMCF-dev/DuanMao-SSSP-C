#include "duan_mao.h"
#include "parallel_sssp.h"
#include "parallel_duan_mao_v2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: %s <sequential|parallel|parallel_v2> [num_threads]\n", argv[0]);
        return 1;
    }

    // Create a simple graph
    Graph* graph = graph_new(4);
    graph_add_edge(graph, 0, 1, 1.0);
    graph_add_edge(graph, 0, 2, 4.0);
    graph_add_edge(graph, 1, 2, 2.0);
    graph_add_edge(graph, 1, 3, 5.0);
    graph_add_edge(graph, 2, 3, 1.0);

    double distance;
    Vector* path = vector_new(10);
    bool found = false;

    if (strcmp(argv[1], "sequential") == 0) {
        DuanMaoSolver* solver = dms_new(graph);
        if (!solver) {
            printf("Failed to create solver\n");
            graph_free(graph);
            vector_free(path);
            return 1;
        }
        found = dms_solve(solver, 0, 3, &distance, path);
        dms_free(solver);
    } else if (strcmp(argv[1], "parallel") == 0) {
        size_t num_threads = (argc > 2) ? atoi(argv[2]) : 4;
        ParallelSSSpSolver* solver = parallel_sssp_new(graph, num_threads);
        if (!solver) {
            printf("Failed to create parallel solver\n");
            graph_free(graph);
            vector_free(path);
            return 1;
        }
        found = parallel_sssp_solve(solver, 0, 3, &distance, path);
        parallel_sssp_free(solver);
    } else if (strcmp(argv[1], "parallel_v2") == 0) {
        ParDuanMaoSolverV2* solver = par_duan_mao_v2_new(graph);
        if (!solver) {
            printf("Failed to create parallel_v2 solver\n");
            graph_free(graph);
            vector_free(path);
            return 1;
        }
        found = par_duan_mao_v2_solve(solver, 0, 3, &distance, path);
        par_duan_mao_v2_free(solver);
    } else {
        printf("Invalid option: %s\n", argv[1]);
        graph_free(graph);
        vector_free(path);
        return 1;
    }

    if (found) {
        printf("Distance: %.2f\n", distance);
        printf("Path: ");
        for (size_t i = 0; i < path->size; ++i) {
            printf("%zu ", path->data[i]);
        }
        printf("\n");
    } else {
        printf("No path found\n");
    }

    vector_free(path);
    graph_free(graph);
    return 0;
}