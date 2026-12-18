#include <stdio.h>

#include "compiler.h"
#include "scanner.h"

static int dumpToken(Token *token, int line) {
  if (token->line != line) {
    printf("%4d ", token->line);
    line = token->line;
  } else {
    printf("   | ");
  }
  printf("%2d %4d ", token->column, token->type);

  putchar('\'');
  for (int i = 0; i < token->length; i++) {
    char c = token->start[i];
    if (c == '\n') {
      fputs("\\n", stdout);
    } else {
      putchar(c);
    }
  }
  printf("'\n");

  return line;
}

void compile(const char *source) {
  Arena arena;
  initArena(&arena, ARENA_SIZE);

  Scanner scanner;
  initScanner(&scanner, &arena, source);
  int line = -1;
  for (;;) {
    Token token = scanToken(&scanner);
    line = dumpToken(&token, line);

    if (token.type == TOKEN_EOF) {
      break;
    }
  }

  freeArena(&arena);
}
