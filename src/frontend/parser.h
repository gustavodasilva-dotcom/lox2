#ifndef lox2_parser_h
#define lox2_parser_h

#include "arena.h"
#include "arguments.h"

void parse(const char *source, Arena *arena, Arguments *arguments);

#endif
