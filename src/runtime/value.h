#ifndef lox2_value_h
#define lox2_value_h

#include "arena.h"

typedef double Value;

typedef struct {
  int capacity;
  int count;
  Value *values;
} ValueArray;

void initValueArray(ValueArray *array);

void writeValueArray(ValueArray *array, Value value, Arena *arena);

void freeValueArray(ValueArray *array, Arena *arena);

void printValue(Value value);

#endif
