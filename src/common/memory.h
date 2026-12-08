#ifndef lox2_memory_h
#define lox2_memory_h

#include "arena.h"
#include "common.h"

// TODO: profile against real-world usage and see which constant makes the best
// performance trade-off between extra grows and wasted space.
#define GROW_CAPACITY(capacity) ((capacity) < 8 ? 8 : (capacity)*2)

#define GROW_ARRAY(type, pointer, oldCount, newCount, arena)                   \
  (type *)reallocateArray(pointer, arena, sizeof(type) * (oldCount),           \
                          sizeof(type) * (newCount), alignof(type))

#define FREE_ARRAY(type, pointer, oldCount, arena)                             \
  reallocateArray(pointer, arena, sizeof(type) * (oldCount), 0, alignof(type))

void *reallocateArray(void *pointer, Arena *arena, size_t oldCount,
                      size_t newCount, size_t align);

void *reallocate(Arena *arena, size_t newCount, size_t align);

#endif
