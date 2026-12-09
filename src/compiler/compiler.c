#include <stdio.h>

#include "compiler.h"
#include "scanner.h"

void compile(const char *source) {
  Scanner scanner;
  initScanner(&scanner, source);
  int line = -1;
  for (;;) {
    Token token = scanToken(&scanner);
    if (token.line != line) {
      printf("%4d ", token.line);
      line = token.line;
    } else {
      printf("   | ");
    }
    printf("%2d %4d '%.*s'\n", token.column, token.type, token.length,
           token.start);

    if (token.type == TOKEN_EOF) {
      break;
    }
  }
}
