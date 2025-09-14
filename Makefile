CC = gcc
CFLAGS = -Wall -Wextra -O2 -lm -fopenmp
TARGET = duan_mao_sssp
SRCS = main.c graph.c utils.c duan_mao.c parallel_sssp.c parallel_duan_mao_v2.c
HEADERS = graph.h utils.h duan_mao.h parallel_sssp.h parallel_duan_mao_v2.h
COMMON_SRCS = graph.c utils.c duan_mao.c parallel_sssp.c parallel_duan_mao_v2.c tests/graph_loader.c

$(TARGET): $(SRCS) $(HEADERS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

benches/rome: $(COMMON_SRCS) $(HEADERS) benches/rome.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/rome.c -o benches/rome

benches/rome_parallel: $(COMMON_SRCS) $(HEADERS) benches/rome_parallel.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/rome_parallel.c -o benches/rome_parallel

benches/livejournal: $(COMMON_SRCS) $(HEADERS) benches/livejournal.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/livejournal.c -o benches/livejournal

benches/livejournal_parallel: $(COMMON_SRCS) $(HEADERS) benches/livejournal_parallel.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/livejournal_parallel.c -o benches/livejournal_parallel

benches/wiki: $(COMMON_SRCS) $(HEADERS) benches/wiki.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/wiki.c -o benches/wiki

benches/wiki_parallel: $(COMMON_SRCS) $(HEADERS) benches/wiki_parallel.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/wiki_parallel.c -o benches/wiki_parallel

benches/wiki2: $(COMMON_SRCS) $(HEADERS) benches/wiki2.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/wiki2.c -o benches/wiki2

benches/v1_vs_v2: $(COMMON_SRCS) $(HEADERS) benches/v1_vs_v2.c
	$(CC) $(CFLAGS) $(COMMON_SRCS) benches/v1_vs_v2.c -o benches/v1_vs_v2

benches: benches/rome benches/rome_parallel benches/livejournal benches/livejournal_parallel benches/wiki benches/wiki_parallel benches/wiki2 benches/v1_vs_v2

clean:
	rm -f $(TARGET) benches/rome benches/rome_parallel benches/livejournal benches/livejournal_parallel benches/wiki benches/wiki_parallel benches/wiki2 benches/v1_vs_v2

.PHONY: clean benches