#include <stdio.h>

#include "memory.h"
#include "value.h"

void initValueArray(ValueArray *array) {
  array->capacity = 0;
  array->count = 0;
  array->values = NULL;
}

void writeValueArray(ValueArray *array, Value value, Arena *arena) {
  if (array->capacity < array->count + 1) {
    int oldCapacity = array->capacity;
    array->capacity = GROW_CAPACITY(oldCapacity);
    array->values =
        GROW_ARRAY(Value, array->values, oldCapacity, array->capacity, arena);
  }

  array->values[array->count] = value;
  array->count++;
}

void freeValueArray(ValueArray *array, Arena *arena) {
  FREE_ARRAY(Value, array->values, array->capacity, arena);
  initValueArray(array);
}

void printValue(Value value) { printf("%g", value); }
