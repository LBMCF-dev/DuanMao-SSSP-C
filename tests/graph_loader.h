#ifndef GRAPH_LOADER_H
#define GRAPH_LOADER_H

#include "../graph.h"
#include <stdbool.h>

Graph* read_dimacs_graph(const char* filename);
Graph* read_snap_graph(const char* filename);
Graph* read_binary_graph(const char* filename);

#endif // GRAPH_LOADER_H