#ifndef lox2_arena_h
#define lox2_arena_h

#include "common.h"

#define ARENA_SIZE 1024 * 1024

#define ARENA_NEW(arena, T) ((T *)allocateArena((arena), sizeof(T), alignof(T)))

typedef struct {
  size_t offset;
  size_t capacity;
  unsigned char *data;
} Arena;

void initArena(Arena *arena, size_t capacity);

void *allocateArena(Arena *arena, size_t size, size_t align);

void resetArena(Arena *arena);

void freeArena(Arena *arena);

#endif
