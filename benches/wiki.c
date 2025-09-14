#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../graph.h"
#include "../duan_mao.h"
#include "../parallel_sssp.h"
#include "../tests/graph_loader.h"

#define NUM_PAIRS 10
#define NUM_RUNS 10

void run_duan_mao_sequential(Graph* graph, size_t* pairs) {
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

void run_parallel_sssp(Graph* graph, size_t* pairs, size_t num_threads) {
    ParallelSSSpSolver* solver = parallel_sssp_new(graph, num_threads);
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

double benchmark_function(void (*func)(Graph*, size_t*), Graph* graph, size_t* pairs) {
    clock_t start = clock();
    for (int run = 0; run < NUM_RUNS; run++) {
        func(graph, pairs);
    }
    clock_t end = clock();
    return (double)(end - start) / CLOCKS_PER_SEC / NUM_RUNS;
}

double benchmark_parallel_function(void (*func)(Graph*, size_t*, size_t), Graph* graph, size_t* pairs, size_t num_threads) {
    clock_t start = clock();
    for (int run = 0; run < NUM_RUNS; run++) {
        func(graph, pairs, num_threads);
    }
    clock_t end = clock();
    return (double)(end - start) / CLOCKS_PER_SEC / NUM_RUNS;
}

int main() {
    const char* path = "data/wiki-talk-graph.bin";
    Graph* graph = read_binary_graph(path);
    if (!graph) {
        fprintf(stderr, "Wiki-Talk graph not found or failed to load from %s\n", path);
        return 1;
    }

    srand(time(NULL));
    size_t* pairs = malloc(NUM_PAIRS * 2 * sizeof(size_t));
    for (int i = 0; i < NUM_PAIRS * 2; i++) {
        pairs[i] = rand() % graph->vertices;
    }

    printf("Benchmarking WikiTalk SSSP\n");

    // Sequential
    double time_seq = benchmark_function(run_duan_mao_sequential, graph, pairs);
    printf("Sequential: %.6f seconds per run\n", time_seq);

    // Parallel with different threads
    size_t threads[] = {8, 12, 16, 24, 32};
    for (size_t i = 0; i < sizeof(threads) / sizeof(threads[0]); i++) {
        double time_par = benchmark_parallel_function(run_parallel_sssp, graph, pairs, threads[i]);
        printf("Parallel %zu threads: %.6f seconds per run\n", threads[i], time_par);
    }

    free(pairs);
    graph_free(graph);
    return 0;
}