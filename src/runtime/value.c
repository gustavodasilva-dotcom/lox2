#include <stdio.h>

#include "array.h"
#include "value.h"

void initValueArray(ValueArray *array) { ARRAY_INIT(array, array->values); }

void writeValueArray(ValueArray *array, Value value) {
  HEAP_ARRAY_PUSH(array, array->values, Value, value);
}

void freeValueArray(ValueArray *array) {
  HEAP_ARRAY_FREE(array, array->values, Value);
}

void printValue(Value value) { printf("%g", value); }
