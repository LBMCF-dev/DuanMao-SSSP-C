#include "graph.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 4

Graph* graph_new(size_t vertices) {
    Graph* graph = malloc(sizeof(Graph));
    if (!graph) return NULL;

    graph->vertices = vertices;
    graph->edges = malloc(vertices * sizeof(Edge*));
    graph->edge_counts = calloc(vertices, sizeof(size_t));
    graph->capacities = malloc(vertices * sizeof(size_t));

    if (!graph->edges || !graph->edge_counts || !graph->capacities) {
        free(graph->edges);
        free(graph->edge_counts);
        free(graph->capacities);
        free(graph);
        return NULL;
    }

    for (size_t i = 0; i < vertices; ++i) {
        graph->edges[i] = NULL;
        graph->capacities[i] = 0;
    }

    return graph;
}

void graph_add_edge(Graph* graph, size_t from, size_t to, double weight) {
    if (from >= graph->vertices) return;

    if (graph->edge_counts[from] >= graph->capacities[from]) {
        size_t new_capacity = graph->capacities[from] == 0 ? INITIAL_CAPACITY : graph->capacities[from] * 2;
        Edge* new_edges = realloc(graph->edges[from], new_capacity * sizeof(Edge));
        if (!new_edges) return;
        graph->edges[from] = new_edges;
        graph->capacities[from] = new_capacity;
    }

    graph->edges[from][graph->edge_counts[from]].to = to;
    graph->edges[from][graph->edge_counts[from]].weight = weight;
    graph->edge_counts[from]++;
}

size_t graph_edge_count(const Graph* graph) {
    size_t count = 0;
    for (size_t i = 0; i < graph->vertices; ++i) {
        count += graph->edge_counts[i];
    }
    return count;
}

void graph_free(Graph* graph) {
    if (!graph) return;
    for (size_t i = 0; i < graph->vertices; ++i) {
        free(graph->edges[i]);
    }
    free(graph->edges);
    free(graph->edge_counts);
    free(graph->capacities);
    free(graph);
}

int graph_save_binary(const Graph* graph, const char* filename) {
    FILE* file = fopen(filename, "wb");
    if (!file) return -1;

    // Write number of vertices
    if (fwrite(&graph->vertices, sizeof(size_t), 1, file) != 1) {
        fclose(file);
        return -1;
    }

    // Write each vertex's edges
    for (size_t i = 0; i < graph->vertices; ++i) {
        size_t count = graph->edge_counts[i];
        if (fwrite(&count, sizeof(size_t), 1, file) != 1) {
            fclose(file);
            return -1;
        }
        if (count > 0) {
            if (fwrite(graph->edges[i], sizeof(Edge), count, file) != count) {
                fclose(file);
                return -1;
            }
        }
    }

    fclose(file);
    return 0;
}

Graph* graph_load_binary(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) return NULL;

    size_t vertices;
    if (fread(&vertices, sizeof(size_t), 1, file) != 1) {
        fclose(file);
        return NULL;
    }

    Graph* graph = graph_new(vertices);
    if (!graph) {
        fclose(file);
        return NULL;
    }

    for (size_t i = 0; i < vertices; ++i) {
        size_t count;
        if (fread(&count, sizeof(size_t), 1, file) != 1) {
            graph_free(graph);
            fclose(file);
            return NULL;
        }
        if (count > 0) {
            // Allocate space for edges
            if (graph->capacities[i] < count) {
                Edge* new_edges = realloc(graph->edges[i], count * sizeof(Edge));
                if (!new_edges) {
                    graph_free(graph);
                    fclose(file);
                    return NULL;
                }
                graph->edges[i] = new_edges;
                graph->capacities[i] = count;
            }
            if (fread(graph->edges[i], sizeof(Edge), count, file) != count) {
                graph_free(graph);
                fclose(file);
                return NULL;
            }
            graph->edge_counts[i] = count;
        }
    }

    fclose(file);
    return graph;
}