#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "array.h"
#include "chunk.h"

static void initLineArray(LineArray *array) { ARRAY_INIT(array, array->runs); }

void initChunk(Chunk *chunk) {
  ARRAY_INIT(chunk, chunk->code);
  initLineArray(&chunk->lines);
  initValueArray(&chunk->constants);
}

static void freeLineArray(LineArray *array) {
  HEAP_ARRAY_FREE(array, array->runs, LineRun);
}

void freeChunk(Chunk *chunk) {
  HEAP_ARRAY_FREE(chunk, chunk->code, uint8_t);
  freeLineArray(&chunk->lines);
  freeValueArray(&chunk->constants);
}

static void writeLineArray(LineArray *array, int offset, int line) {
  if (array->count > 0 && array->runs[array->count - 1].line == line) {
    return;
  }

  LineRun lineRun;
  lineRun.offset = offset;
  lineRun.line = line;

  HEAP_ARRAY_PUSH(array, array->runs, LineRun, lineRun);
}

void writeChunk(Chunk *chunk, uint8_t byte, int line) {
  writeLineArray(&chunk->lines, chunk->count, line);

  HEAP_ARRAY_PUSH(chunk, chunk->code, uint8_t, byte);
}

static int addConstant(Chunk *chunk, Value value) {
  writeValueArray(&chunk->constants, value);
  return chunk->constants.count - 1;
}

void writeConstant(Chunk *chunk, Value value, int line) {
  // TODO: consider variable-length integer encoding to avoid the limitation.
  if (chunk->constants.count >= 0x1000000) { // 16,777,216
    fprintf(stderr, "Too many constants in one chunk. Maximum supported index "
                    "is 16,777,215.\n");
    exit(1);
  }

  int constant = addConstant(chunk, value);
  if (constant <= 255) {
    writeChunk(chunk, OP_CONSTANT, line);
    writeChunk(chunk, constant, line);
  } else {
    // Big-Endian.
    uint8_t buffer[3];
    buffer[0] = (constant >> 16) & 0xFF;
    buffer[1] = (constant >> 8) & 0xFF;
    buffer[2] = constant & 0xFF;

    writeChunk(chunk, OP_CONSTANT_LONG, line);
    writeChunk(chunk, buffer[0], line);
    writeChunk(chunk, buffer[1], line);
    writeChunk(chunk, buffer[2], line);
  }
}

int getChunkLine(const Chunk *chunk, int offset) {
  const LineArray *lines = &chunk->lines;

  assert(offset >= 0);
  assert(offset < chunk->count);
  assert(lines->count > 0);

  for (int i = 1; i < lines->count; i++) {
    if (offset < lines->runs[i].offset) {
      return lines->runs[i - 1].line;
    }
  }

  return lines->runs[lines->count - 1].line;
}
