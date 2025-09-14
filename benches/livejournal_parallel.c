#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../graph.h"
#include "../duan_mao.h"
#include "../parallel_duan_mao_v2.h"
#include "../tests/graph_loader.h"

#define NUM_PAIRS 5
#define NUM_RUNS 10

void run_duan_mao_v2(Graph* graph, size_t* pairs) {
    printf("Starting sequential Duan Mao V2\n");
    DuanMaoSolver* solver = dms_new(graph);
    for (int i = 0; i < NUM_PAIRS * 2; i += 2) {
        size_t source = pairs[i];
        size_t goal = pairs[i + 1];
        double distance;
        Vector* path = vector_new(10);
        dms_solve(solver, source, goal, &distance, path);
        vector_free(path);
    }
    dms_free(solver);
}

void run_parallel_duan_mao_v2(Graph* graph, size_t* pairs) {
    printf("Starting parallel Duan Mao V2\n");
    ParDuanMaoSolverV2* solver = par_duan_mao_v2_new(graph);
    for (int i = 0; i < NUM_PAIRS * 2; i += 2) {
        size_t source = pairs[i];
        size_t goal = pairs[i + 1];
        double distance;
        Vector* path = vector_new(10);
        par_duan_mao_v2_solve(solver, source, goal, &distance, path);
        vector_free(path);
    }
    par_duan_mao_v2_free(solver);
}

double benchmark_function(void (*func)(Graph*, size_t*), Graph* graph, size_t* pairs) {
    clock_t start = clock();
    for (int run = 0; run < NUM_RUNS; run++) {
        func(graph, pairs);
    }
    clock_t end = clock();
    return (double)(end - start) / CLOCKS_PER_SEC / NUM_RUNS;
}

int main() {
    const char* path = "data/soc-LiveJournal1.txt";
    Graph* graph = read_snap_graph(path);
    if (!graph) {
        fprintf(stderr, "LiveJournal dataset not found or failed to load from %s\n", path);
        return 1;
    }

    srand(time(NULL));
    size_t* pairs = malloc(NUM_PAIRS * 2 * sizeof(size_t));
    for (int i = 0; i < NUM_PAIRS * 2; i++) {
        pairs[i] = rand() % graph->vertices;
    }

    printf("Benchmarking LiveJournal SSSP (Parallel)\n");
    printf("Graph loaded with %zu vertices\n", graph->vertices);

    // Duan Mao V2
    double time_v2 = benchmark_function(run_duan_mao_v2, graph, pairs);
    printf("Duan Mao V2: %.6f seconds per run\n", time_v2);

    // Parallel Duan Mao V2
    double time_par = benchmark_function(run_parallel_duan_mao_v2, graph, pairs);
    printf("Parallel Duan Mao V2: %.6f seconds per run\n", time_par);

    free(pairs);
    graph_free(graph);
    return 0;
}