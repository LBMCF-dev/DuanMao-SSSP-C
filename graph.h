#ifndef GRAPH_H
#define GRAPH_H

#include <stddef.h>

typedef struct {
    size_t to;
    double weight;
} Edge;

typedef struct {
    size_t vertices;
    Edge** edges;
    size_t* edge_counts;
    size_t* capacities;
} Graph;

Graph* graph_new(size_t vertices);
void graph_add_edge(Graph* graph, size_t from, size_t to, double weight);
size_t graph_edge_count(const Graph* graph);
void graph_free(Graph* graph);
int graph_save_binary(const Graph* graph, const char* filename);
Graph* graph_load_binary(const char* filename);

#endif // GRAPH_H