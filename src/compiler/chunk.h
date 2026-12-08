#ifndef lox2_chunk_h
#define lox2_chunk_h

#include "arena.h"
#include "common.h"
#include "value.h"

typedef enum {
  OP_CONSTANT,
  OP_CONSTANT_LONG,
  OP_ADD,
  OP_SUBTRACT,
  OP_MULTIPLY,
  OP_DIVIDE,
  OP_NEGATE,
  OP_RETURN,
} OpCode;

typedef struct {
  int offset;
  int line;
} LineRun;

typedef struct {
  int count;
  int capacity;
  LineRun *runs;
} LineArray;

typedef struct {
  int count;
  int capacity;
  uint8_t *code;
  LineArray lines;
  ValueArray constants;
} Chunk;

void initChunk(Chunk *chunk);

void freeChunk(Chunk *chunk, Arena *arena);

void writeChunk(Chunk *chunk, uint8_t byte, int line, Arena *arena);

void writeConstant(Chunk *chunk, Value value, int line, Arena *arena);

int getChunkLine(const Chunk *chunk, int offset);

#endif
