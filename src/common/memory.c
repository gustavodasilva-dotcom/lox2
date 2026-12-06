#include <stdlib.h>
#include <string.h>

#include "memory.h"

void *reallocateArray(void *pointer, Arena *arena, size_t oldCount,
                      size_t newSize, size_t align) {
  void *result = reallocate(arena, newSize, align);
  if (result == NULL) {
    return NULL;
  }

  if (oldCount > 0) {
    memcpy(result, pointer, newSize);
  }

  return result;
}

void *reallocate(Arena *arena, size_t newSize, size_t align) {
  if (newSize == 0) {
    destroyArena(arena);
    return NULL;
  }

  void *result = allocateArena(arena, newSize, align);
  if (result == NULL) {
    exit(1);
  }

  return result;
}
