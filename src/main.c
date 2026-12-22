#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arguments.h"
#include "vm.h"

static void repl(VM *vm, Arguments *arguments) {
  char line[1024];
  for (;;) {
    printf("> ");

    if (!fgets(line, sizeof(line), stdin)) {
      printf("\n");
      break;
    }

    interpret(vm, line, arguments);
  }
}

static char *readFile(const char *path) {
  FILE *file = fopen(path, "rb");
  if (file == NULL) {
    fprintf(stderr, "Could not open file \"%s\".\n", path);
    exit(74);
  }

  fseek(file, 0L, SEEK_END);
  size_t fileSize = ftell(file);
  rewind(file);

  char *buffer = (char *)malloc(fileSize + 1);
  if (buffer == NULL) {
    fprintf(stderr, "Not enough memory to read \"%s\".\n", path);
    exit(74);
  }

  size_t bytesRead = fread(buffer, sizeof(char), fileSize, file);
  if (bytesRead < fileSize) {
    fprintf(stderr, "Could not read file \"%s\".\n", path);
    exit(74);
  }

  buffer[bytesRead] = '\0';

  fclose(file);
  return buffer;
}

static void runFile(VM *vm, Arguments *arguments) {
  char *source = readFile(arguments->sourceFile);
  InterpretResult result = interpret(vm, source, arguments);
  free(source);

  if (result == INTERPRET_COMPILE_ERROR) {
    exit(65);
  }

  if (result == INTERPRET_RUNTIME_ERROR) {
    exit(70);
  }
}

int main(int argc, const char *argv[]) {
  VM vm;
  initVM(&vm);

  Arguments arguments;
  defineArguments(&arguments, argc, argv);

  if (arguments.sourceFile != NULL) {
    runFile(&vm, &arguments);
  } else {
    repl(&vm, &arguments);
  }

  freeVM(&vm);
  return 0;
}
