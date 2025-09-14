#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdbool.h>

#define INFINITY 1e100

typedef struct {
    size_t vertex;
    double distance;
} VertexDistance;

typedef struct {
    VertexDistance* data;
    size_t size;
    size_t capacity;
} PriorityQueue;

typedef struct {
    size_t* data;
    size_t size;
    size_t capacity;
} Vector;

typedef struct {
    bool* bits;
    size_t size;
} BitSet;

// PriorityQueue functions
PriorityQueue* pq_new(size_t capacity);
void pq_free(PriorityQueue* pq);
void pq_push(PriorityQueue* pq, size_t vertex, double distance);
VertexDistance pq_pop(PriorityQueue* pq);
bool pq_empty(const PriorityQueue* pq);

// Vector functions
Vector* vector_new(size_t capacity);
void vector_free(Vector* vec);
void vector_push(Vector* vec, size_t value);
bool vector_contains(const Vector* vec, size_t value);
void vector_clear(Vector* vec);

// BitSet functions
BitSet* bitset_new(size_t size);
void bitset_free(BitSet* bs);
void bitset_set(BitSet* bs, size_t index);
void bitset_unset(BitSet* bs, size_t index);
bool bitset_get(const BitSet* bs, size_t index);

#endif // UTILS_H