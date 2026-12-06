#include <stdlib.h>

#include "arena.h"

void initArena(Arena *arena, size_t capacity) {
  arena->offset = 0;
  arena->capacity = capacity;

  unsigned char *data = malloc(capacity);
  if (data == NULL) {
    exit(1);
  }

  arena->data = data;
}

void *allocateArena(Arena *arena, size_t size, size_t align) {
  if (arena->data == NULL) {
    return NULL;
  }

  if (size == 0) {
    return NULL;
  }

  // Alignment must be a nonzero power of two.
  if (align == 0 || (align & (align - 1)) != 0) {
    return NULL;
  }

  if (arena->offset > arena->capacity) {
    return NULL;
  }

  size_t padding = (-arena->offset) & (align - 1);
  size_t available = arena->capacity - arena->offset;

  if (padding > available) {
    return NULL;
  }

  if (size > available) {
    return NULL;
  }

  if (size > available - padding) {
    return NULL;
  }

  size_t start = arena->offset + padding;
  arena->offset = start + size;

  return arena->data + start;
}

void resetArena(Arena *arena) { arena->offset = 0; }

void destroyArena(Arena *arena) {
  if (arena->data == NULL) {
    return;
  }

  free(arena->data);

  arena->offset = 0;
  arena->capacity = 0;
  arena->data = NULL;
}
