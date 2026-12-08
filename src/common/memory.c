#include <stdlib.h>
#include <string.h>

#include "memory.h"

void *reallocateArray(void *pointer, Arena *arena, size_t oldCount,
                      size_t newCount, size_t align) {
  void *result = reallocate(arena, newCount, align);
  if (result == NULL) {
    return NULL;
  }

  if (oldCount > 0) {
    memcpy(result, pointer, oldCount);
  }

  return result;
}

void *reallocate(Arena *arena, size_t newCount, size_t align) {
  if (newCount == 0) {
    destroyArena(arena);
    return NULL;
  }

  void *result = allocateArena(arena, newCount, align);
  if (result == NULL) {
    exit(1);
  }

  return result;
}
