#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../graph.h"
#include "../parallel_sssp.h"
#include "../parallel_duan_mao_v2.h"
#include "../tests/graph_loader.h"

#define NUM_PAIRS 10
#define NUM_RUNS 10
#define NUM_THREADS 8

void run_parallel_sssp(Graph* graph, size_t* pairs) {
    ParallelSSSpSolver* solver = parallel_sssp_new(graph, NUM_THREADS);
    for (int i = 0; i < NUM_PAIRS * 2; i += 2) {
        size_t source = pairs[i];
        size_t goal = pairs[i + 1];
        double distance;
        Vector* path = vector_new(10);
        parallel_sssp_solve(solver, source, goal, &distance, path);
        vector_free(path);
    }
    parallel_sssp_free(solver);
}

void run_par_duan_mao_v2(Graph* graph, size_t* pairs) {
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

void benchmark_dataset(const char* name, Graph* graph) {
    if (!graph) {
        printf("%s: Graph not loaded\n", name);
        return;
    }

    srand(time(NULL));
    size_t* pairs = malloc(NUM_PAIRS * 2 * sizeof(size_t));
    for (int i = 0; i < NUM_PAIRS * 2; i++) {
        pairs[i] = rand() % graph->vertices;
    }

    printf("Benchmarking %s SSSP (V1 vs V2)\n", name);

    double time_v1 = benchmark_function(run_parallel_sssp, graph, pairs);
    printf("V1: %.6f seconds per run\n", time_v1);

    double time_v2 = benchmark_function(run_par_duan_mao_v2, graph, pairs);
    printf("V2: %.6f seconds per run\n", time_v2);

    free(pairs);
}

int main() {
    // Rome99
    const char* rome_path = "../tests/test_data/Rome99";
    Graph* rome_graph = read_dimacs_graph(rome_path);
    benchmark_dataset("Rome99", rome_graph);
    if (rome_graph) graph_free(rome_graph);

    // Wiki
    const char* wiki_path = "data/wiki-talk-graph.bin";
    Graph* wiki_graph = read_binary_graph(wiki_path);
    benchmark_dataset("Wiki", wiki_graph);
    if (wiki_graph) graph_free(wiki_graph);

    return 0;
}