#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define INITIAL_CAPACITY 16

// PriorityQueue implementation (min-heap)
PriorityQueue* pq_new(size_t capacity) {
    PriorityQueue* pq = malloc(sizeof(PriorityQueue));
    if (!pq) return NULL;
    pq->data = malloc(capacity * sizeof(VertexDistance));
    if (!pq->data) {
        free(pq);
        return NULL;
    }
    pq->size = 0;
    pq->capacity = capacity;
    return pq;
}

void pq_free(PriorityQueue* pq) {
    if (!pq) return;
    free(pq->data);
    free(pq);
}

static void pq_swap(VertexDistance* a, VertexDistance* b) {
    VertexDistance temp = *a;
    *a = *b;
    *b = temp;
}

static void pq_heapify_up(PriorityQueue* pq, size_t index) {
    while (index > 0) {
        size_t parent = (index - 1) / 2;
        if (pq->data[index].distance < pq->data[parent].distance ||
            (pq->data[index].distance == pq->data[parent].distance &&
             pq->data[index].vertex < pq->data[parent].vertex)) {
            pq_swap(&pq->data[index], &pq->data[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

static void pq_heapify_down(PriorityQueue* pq, size_t index) {
    size_t size = pq->size;
    while (true) {
        size_t left = 2 * index + 1;
        size_t right = 2 * index + 2;
        size_t smallest = index;

        if (left < size && (pq->data[left].distance < pq->data[smallest].distance ||
            (pq->data[left].distance == pq->data[smallest].distance &&
             pq->data[left].vertex < pq->data[smallest].vertex))) {
            smallest = left;
        }
        if (right < size && (pq->data[right].distance < pq->data[smallest].distance ||
            (pq->data[right].distance == pq->data[smallest].distance &&
             pq->data[right].vertex < pq->data[smallest].vertex))) {
            smallest = right;
        }
        if (smallest != index) {
            pq_swap(&pq->data[index], &pq->data[smallest]);
            index = smallest;
        } else {
            break;
        }
    }
}

void pq_push(PriorityQueue* pq, size_t vertex, double distance) {
    if (pq->size >= pq->capacity) {
        pq->capacity *= 2;
        VertexDistance* new_data = realloc(pq->data, pq->capacity * sizeof(VertexDistance));
        if (!new_data) return;
        pq->data = new_data;
    }
    pq->data[pq->size].vertex = vertex;
    pq->data[pq->size].distance = distance;
    pq->size++;
    pq_heapify_up(pq, pq->size - 1);
}

VertexDistance pq_pop(PriorityQueue* pq) {
    if (pq->size == 0) {
        return (VertexDistance){0, INFINITY};
    }
    VertexDistance result = pq->data[0];
    pq->data[0] = pq->data[pq->size - 1];
    pq->size--;
    pq_heapify_down(pq, 0);
    return result;
}

bool pq_empty(const PriorityQueue* pq) {
    return pq->size == 0;
}

// Vector implementation
Vector* vector_new(size_t capacity) {
    Vector* vec = malloc(sizeof(Vector));
    if (!vec) return NULL;
    vec->data = malloc(capacity * sizeof(size_t));
    if (!vec->data) {
        free(vec);
        return NULL;
    }
    vec->size = 0;
    vec->capacity = capacity;
    return vec;
}

void vector_free(Vector* vec) {
    if (!vec) return;
    free(vec->data);
    free(vec);
}

void vector_push(Vector* vec, size_t value) {
    if (vec->size >= vec->capacity) {
        vec->capacity *= 2;
        size_t* new_data = realloc(vec->data, vec->capacity * sizeof(size_t));
        if (!new_data) return;
        vec->data = new_data;
    }
    vec->data[vec->size++] = value;
}

bool vector_contains(const Vector* vec, size_t value) {
    for (size_t i = 0; i < vec->size; ++i) {
        if (vec->data[i] == value) return true;
    }
    return false;
}

void vector_clear(Vector* vec) {
    vec->size = 0;
}

// BitSet implementation
BitSet* bitset_new(size_t size) {
    BitSet* bs = malloc(sizeof(BitSet));
    if (!bs) return NULL;
    bs->bits = calloc(size, sizeof(bool));
    if (!bs->bits) {
        free(bs);
        return NULL;
    }
    bs->size = size;
    return bs;
}

void bitset_free(BitSet* bs) {
    if (!bs) return;
    free(bs->bits);
    free(bs);
}

void bitset_set(BitSet* bs, size_t index) {
    if (index < bs->size) {
        bs->bits[index] = true;
    }
}

void bitset_unset(BitSet* bs, size_t index) {
    if (index < bs->size) {
        bs->bits[index] = false;
    }
}

bool bitset_get(const BitSet* bs, size_t index) {
    return index < bs->size ? bs->bits[index] : false;
}