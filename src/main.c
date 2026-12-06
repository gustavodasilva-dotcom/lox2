#include "chunk.h"
#include "debug.h"

int main(int argc, const char *argv[]) {
  Arena arena;
  initArena(&arena, 1024 * 1024);

  Chunk chunk;
  initChunk(&chunk);

  writeConstant(&chunk, 1.2, 123, &arena);
  writeConstant(&chunk, 1.4, 123, &arena);
  writeConstant(&chunk, 1.6, 133, &arena);

  writeChunk(&chunk, OP_RETURN, 133, &arena);

  disassembleChunk(&chunk, "test chunk");
  freeChunk(&chunk, &arena);

  return 0;
}
