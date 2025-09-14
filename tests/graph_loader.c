#include "graph_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Graph* read_dimacs_graph(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error opening file: %s\n", filename);
        return NULL;
    }

    Graph* graph = NULL;
    char line[1024];

    while (fgets(line, sizeof(line), file)) {
        char* token = strtok(line, " \t\n");
        if (!token || token[0] == 'c') continue; // Comment or empty

        if (strcmp(token, "p") == 0) {
            // Problem line: p sp <nodes> <edges>
            token = strtok(NULL, " \t\n"); // skip "sp"
            token = strtok(NULL, " \t\n"); // nodes
            size_t vertices = atoi(token);
            graph = graph_new(vertices);
        } else if (strcmp(token, "a") == 0) {
            // Arc descriptor: a <from> <to> <weight>
            token = strtok(NULL, " \t\n"); // from
            size_t from = atoi(token) - 1; // 0-based
            token = strtok(NULL, " \t\n"); // to
            size_t to = atoi(token) - 1; // 0-based
            token = strtok(NULL, " \t\n"); // weight
            double weight = atof(token);
            if (graph) {
                graph_add_edge(graph, from, to, weight);
            }
        }
    }

    fclose(file);
    return graph;
}

Graph* read_snap_graph(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error opening file: %s\n", filename);
        return NULL;
    }

    Graph* graph = NULL;
    char line[1024];
    size_t max_vertex = 0;

    // First pass to find max vertex
    while (fgets(line, sizeof(line), file)) {
        size_t from, to;
        if (sscanf(line, "%zu %zu", &from, &to) == 2) {
            if (from > max_vertex) max_vertex = from;
            if (to > max_vertex) max_vertex = to;
        }
    }

    size_t vertices = max_vertex + 1;
    graph = graph_new(vertices);

    // Reset file
    fseek(file, 0, SEEK_SET);

    while (fgets(line, sizeof(line), file)) {
        size_t from, to;
        double weight = 1.0;
        if (sscanf(line, "%zu %zu %lf", &from, &to, &weight) >= 2) {
            if (from < vertices && to < vertices) {
                graph_add_edge(graph, from, to, weight);
            }
        }
    }

    fclose(file);
    return graph;
}

Graph* read_binary_graph(const char* filename) {
    return graph_load_binary(filename);
}