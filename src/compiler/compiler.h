#ifndef lox2_compiler_h
#define lox2_compiler_h

#include "arguments.h"
#include "vm.h"

bool compile(const char *source, Chunk *chunk, Arguments *arguments);

#endif
