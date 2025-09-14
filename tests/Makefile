CC = gcc
CFLAGS = -Wall -Wextra -O2 -lm -I..
TARGET_INTEGRATION = integration_test
TARGET_SANITY = sanity_test

SRCS_COMMON = ../graph.c ../utils.c ../duan_mao.c graph_loader.c

$(TARGET_INTEGRATION): integration_test.c $(SRCS_COMMON)
	$(CC) $(CFLAGS) integration_test.c $(SRCS_COMMON) -o $(TARGET_INTEGRATION)

$(TARGET_SANITY): sanity_tests.c $(SRCS_COMMON)
	$(CC) $(CFLAGS) sanity_tests.c $(SRCS_COMMON) -o $(TARGET_SANITY)

all: $(TARGET_INTEGRATION) $(TARGET_SANITY)

clean:
	del /Q $(TARGET_INTEGRATION).exe $(TARGET_SANITY).exe

.PHONY: all clean