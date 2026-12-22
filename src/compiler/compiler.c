#include "compiler.h"
#include "parser.h"

bool compile(const char *source, Chunk *chunk, Arguments *arguments) {
  Arena arena;
  initArena(&arena, ARENA_SIZE);

  parse(source, &arena, arguments);

  freeArena(&arena);
  return true;
}
