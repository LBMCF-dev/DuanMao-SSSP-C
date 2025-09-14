#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <wininet.h>
#include <io.h>
#include <direct.h>
#include "graph.h"

#define WIKI_TALK_URL "https://snap.stanford.edu/data/wiki-Talk.txt.gz"
#define WIKI_TALK_GZ_FILENAME "wiki-Talk.txt.gz"
#define WIKI_TALK_FILENAME "wiki-Talk.txt"
#define OUTPUT_FILENAME "wiki-talk-graph.bin"

int download_file(const char* url, const char* path) {
    HINTERNET hInternet = InternetOpen("fetch_data", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) return -1;

    HINTERNET hUrl = InternetOpenUrl(hInternet, url, NULL, 0, INTERNET_FLAG_RELOAD, 0);
    if (!hUrl) {
        InternetCloseHandle(hInternet);
        return -1;
    }

    FILE* fp = fopen(path, "wb");
    if (!fp) {
        InternetCloseHandle(hUrl);
        InternetCloseHandle(hInternet);
        return -1;
    }

    char buffer[8192];
    DWORD bytesRead;
    while (InternetReadFile(hUrl, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        fwrite(buffer, 1, bytesRead, fp);
    }

    fclose(fp);
    InternetCloseHandle(hUrl);
    InternetCloseHandle(hInternet);
    return 0;
}

Graph* parse_wiki_talk_to_graph(const char* txt_path) {
    FILE* file = fopen(txt_path, "r");
    if (!file) return NULL;

    char line[1024];
    size_t max_node = 0;
    size_t line_count = 0;

    // First pass to find max_node
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#') continue;
        unsigned int u, v;
        if (sscanf(line, "%u %u", &u, &v) == 2) {
            if (u > max_node) max_node = u;
            if (v > max_node) max_node = v;
            line_count++;
            if (line_count % 100000 == 0) {
                printf("Parsed %zu edges...\n", line_count);
            }
        }
    }

    printf("Found %zu edges, max node ID: %zu\n", line_count, max_node);

    Graph* graph = graph_new(max_node + 1);
    if (!graph) {
        fclose(file);
        return NULL;
    }

    // Reset to beginning
    fseek(file, 0, SEEK_SET);

    line_count = 0;
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#') continue;
        unsigned int u, v;
        if (sscanf(line, "%u %u", &u, &v) == 2) {
            graph_add_edge(graph, u, v, 1.0);
            line_count++;
            if (line_count % 100000 == 0) {
                printf("Added %zu edges to graph...\n", line_count);
            }
        }
    }

    fclose(file);
    printf("Graph built with %zu nodes and %zu edges.\n", graph->vertices, graph_edge_count(graph));
    return graph;
}

int main() {
    const char* data_dir = "data";
    if (_access(data_dir, 0) != 0) {
        _mkdir(data_dir);
    }

    char wiki_talk_gz_path[256];
    sprintf(wiki_talk_gz_path, "%s/%s", data_dir, WIKI_TALK_GZ_FILENAME);

    char wiki_talk_path[256];
    sprintf(wiki_talk_path, "%s/%s", data_dir, WIKI_TALK_FILENAME);

    char output_path[256];
    sprintf(output_path, "%s/%s", data_dir, OUTPUT_FILENAME);

    // Check if output exists
    if (_access(output_path, 0) == 0) {
        printf("Wiki-Talk graph already processed at %s\n", output_path);
        Graph* graph = graph_load_binary(output_path);
        if (graph) {
            printf("Successfully loaded graph with %zu vertices and %zu edges\n", graph->vertices, graph_edge_count(graph));
            graph_free(graph);
            return 0;
        } else {
            printf("Error loading existing graph, will regenerate\n");
            remove(output_path);
        }
    }

    // Download if needed
    if (_access(wiki_talk_gz_path, 0) != 0) {
        printf("Downloading Wiki-Talk dataset...\n");
        if (download_file(WIKI_TALK_URL, wiki_talk_gz_path) != 0) {
            fprintf(stderr, "Failed to download file\n");
            return 1;
        }
    } else {
        printf("Wiki-Talk dataset already downloaded.\n");
    }

    // Unzip if needed
    if (_access(wiki_talk_path, 0) != 0) {
        printf("Unzipping dataset...\n");
        char cmd[2048];
        sprintf(cmd, "powershell -Command \"try { $stream = New-Object System.IO.FileStream('%s', [System.IO.FileMode]::Open); $gzip = New-Object System.IO.Compression.GZipStream($stream, [System.IO.Compression.CompressionMode]::Decompress); $out = New-Object System.IO.FileStream('%s', [System.IO.FileMode]::Create); $gzip.CopyTo($out); $out.Close(); $gzip.Close(); $stream.Close(); Write-Host 'Decompressed successfully'; } catch { Write-Host 'Error decompressing'; exit 1 }\"", wiki_talk_gz_path, wiki_talk_path);
        if (system(cmd) != 0) {
            fprintf(stderr, "Failed to unzip file %s\n", wiki_talk_gz_path);
            return 1;
        }
    }

    // Parse
    printf("Processing Wiki-Talk dataset...\n");
    Graph* graph = parse_wiki_talk_to_graph(wiki_talk_path);
    if (!graph) {
        fprintf(stderr, "Failed to parse graph\n");
        return 1;
    }

    // Save
    if (graph_save_binary(graph, output_path) != 0) {
        fprintf(stderr, "Failed to save graph\n");
        graph_free(graph);
        return 1;
    }

    printf("Successfully processed Wiki-Talk dataset!\n");
    printf("Graph: %zu vertices, %zu edges\n", graph->vertices, graph_edge_count(graph));
    printf("Saved to: %s\n", output_path);

    graph_free(graph);
    return 0;
}