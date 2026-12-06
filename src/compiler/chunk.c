#include <stdio.h>
#include <stdlib.h>

#include "chunk.h"
#include "memory.h"

static void initLineArray(LineArray *array) {
  array->count = 0;
  array->capacity = 0;
  array->runs = NULL;
}

void initChunk(Chunk *chunk) {
  chunk->count = 0;
  chunk->capacity = 0;
  chunk->code = NULL;
  initLineArray(&chunk->lines);
  initValueArray(&chunk->constants);
}

static void freeLineArray(LineArray *array, Arena *arena) {
  FREE_ARRAY(LineRun, array->runs, array->capacity, arena);
  initLineArray(array);
}

void freeChunk(Chunk *chunk, Arena *arena) {
  FREE_ARRAY(uint8_t, chunk->code, chunk->capacity, arena);
  freeLineArray(&chunk->lines, arena);
  freeValueArray(&chunk->constants, arena);
  initChunk(chunk);
}

static void writeLineArray(LineArray *array, int offset, int line,
                           Arena *arena) {
  if (array->count > 0 && array->runs[array->count - 1].line == line) {
    return;
  }

  if (array->capacity < array->count + 1) {
    int oldCapacity = array->capacity;
    array->capacity = GROW_CAPACITY(oldCapacity);
    array->runs =
        GROW_ARRAY(LineRun, array->runs, oldCapacity, array->capacity, arena);
  }

  array->runs[array->count] = (LineRun){.offset = offset, .line = line};
  array->count++;
}

void writeChunk(Chunk *chunk, uint8_t byte, int line, Arena *arena) {
  if (chunk->capacity < chunk->count + 1) {
    int oldCapacity = chunk->capacity;
    chunk->capacity = GROW_CAPACITY(oldCapacity);
    chunk->code =
        GROW_ARRAY(uint8_t, chunk->code, oldCapacity, chunk->capacity, arena);
  }

  writeLineArray(&chunk->lines, chunk->count, line, arena);

  chunk->code[chunk->count] = byte;
  chunk->count++;
}

static int addConstant(Chunk *chunk, Value value, Arena *arena) {
  writeValueArray(&chunk->constants, value, arena);
  return chunk->constants.count - 1;
}

void writeConstant(Chunk *chunk, Value value, int line, Arena *arena) {
  // TODO: consider variable-length integer encoding to avoid the limitation.
  if (chunk->constants.count >= 0x1000000) { // 16,777,216
    fprintf(stderr, "Too many constants in one chunk. Maximum supported index "
                    "is 16,777,215.\n");
    exit(1);
  }

  int constant = addConstant(chunk, value, arena);
  if (constant <= 255) {
    writeChunk(chunk, OP_CONSTANT, line, arena);
    writeChunk(chunk, constant, line, arena);
  } else {
    // Big-Endian.
    uint8_t buffer[3];
    buffer[0] = (constant >> 16) & 0xFF;
    buffer[1] = (constant >> 8) & 0xFF;
    buffer[2] = constant & 0xFF;

    writeChunk(chunk, OP_CONSTANT_LONG, line, arena);
    writeChunk(chunk, buffer[0], line, arena);
    writeChunk(chunk, buffer[1], line, arena);
    writeChunk(chunk, buffer[2], line, arena);
  }
}

int getChunkLine(const Chunk *chunk, int offset) {
  const LineArray *lines = &chunk->lines;
  for (int i = 0; i < lines->count; i++) {
    if (offset < lines->runs[i + 1].offset) {
      return lines->runs[i].line;
    }
  }

  return lines->runs[lines->count - 1].line;
}
