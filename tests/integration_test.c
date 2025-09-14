#include "../duan_mao.h"
#include "graph_loader.h"
#include <stdio.h>
#include <assert.h>

void test_sssp_from_file() {
    Graph* graph = read_dimacs_graph("tests/test_data/Rome99");
    if (!graph) {
        printf("Failed to load graph\n");
        return;
    }

    DuanMaoSolver* solver = dms_new(graph);
    if (!solver) {
        printf("Failed to create solver\n");
        graph_free(graph);
        return;
    }

    // Find a path to a node we know is reachable
    double distance;
    Vector* path = vector_new(10);
    bool result = dms_solve(solver, 0, 3352, &distance, path);

    assert(result);
    assert(distance > 0.0 && distance < INFINITY);
    assert(path->size >= 2);
    assert(path->data[0] == 0);
    assert(path->data[path->size - 1] == 3352);

    printf("Integration test passed: distance=%.2f, path length=%zu\n", distance, path->size);

    vector_free(path);
    dms_free(solver);
    graph_free(graph);
}

int main() {
    test_sssp_from_file();
    printf("All integration tests passed!\n");
    return 0;
}