#include "chunk.h"
#include "debug.h"
#include "vm.h"

int main(int argc, const char *argv[]) {
  Arena arena;
  initArena(&arena, 1024 * 1024);

  VM vm;
  initVM(&vm, &arena);

  Chunk chunk;
  initChunk(&chunk);

  writeConstant(&chunk, 1.2, 123, &arena);
  writeConstant(&chunk, 3.4, 123, &arena);

  writeChunk(&chunk, OP_ADD, 123, &arena);

  writeConstant(&chunk, 5.6, 133, &arena);

  writeChunk(&chunk, OP_DIVIDE, 133, &arena);
  writeChunk(&chunk, OP_NEGATE, 133, &arena);

  writeChunk(&chunk, OP_RETURN, 133, &arena);

  disassembleChunk(&chunk, "test chunk");
  interpret(&vm, &chunk);
  freeVM(&vm);
  freeChunk(&chunk, &arena);

  return 0;
}
