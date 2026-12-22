#ifndef lox2_arguments_h
#define lox2_arguments_h

#include "common.h"

typedef struct {
  const char *sourceFile;
  bool dumpTokens;
  bool dumpAst;
} Arguments;

void defineArguments(Arguments *arguments, int argc, const char *argv[]);

#endif
