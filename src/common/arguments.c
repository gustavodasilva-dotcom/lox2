#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arguments.h"

static void initArguments(Arguments *arguments) {
  arguments->sourceFile = NULL;
  arguments->dumpTokens = false;
  arguments->dumpAst = false;
}

static void usage(FILE *stream, const char *program, int status) {
  fprintf(stream,
          "Usage: %s [options] [path]\n"
          "\n"
          "Run a Lox source file, or start the REPL when no path is given.\n"
          "\n"
          "Options:\n"
          "  -t, --dump-tokens  Print the tokens produced by the scanner.\n"
          "  -a, --dump-ast     Print the abstract syntax tree.\n"
          "  -h, --help         Show this help message.\n",
          program);
  exit(status);
}

void defineArguments(Arguments *arguments, int argc, const char *argv[]) {
  initArguments(arguments);

  for (int i = 1; i < argc; i++) {
    const char *s = argv[i];

    if (strcmp(s, "-t") == 0 || strcmp(s, "--dump-tokens") == 0) {
      arguments->dumpTokens = true;
    } else if (strcmp(s, "-a") == 0 || strcmp(s, "--dump-ast") == 0) {
      arguments->dumpAst = true;
    } else if (strcmp(s, "-h") == 0 || strcmp(s, "--help") == 0) {
      usage(stdout, argv[0], 0);
    } else if (s[0] != '-' && arguments->sourceFile == NULL) {
      arguments->sourceFile = s;
    } else {
      usage(stderr, argv[0], 64);
    }
  }
}
