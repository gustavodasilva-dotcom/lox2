#ifndef lox2_array_h
#define lox2_array_h

#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "common.h"
#include "memory.h"

#define ARRAY_INIT(array, buffer)                                              \
  do {                                                                         \
    (array)->count = 0;                                                        \
    (array)->capacity = 0;                                                     \
    (buffer) = NULL;                                                           \
  } while (false)

#define HEAP_ARRAY_PUSH(array, buffer, type, value)                            \
  do {                                                                         \
    if ((array)->capacity < (array)->count + 1) {                              \
      int oldCapacity = array->capacity;                                       \
      int newCapacity = GROW_CAPACITY(oldCapacity);                            \
                                                                               \
      (buffer) = GROW_ARRAY(type, (buffer), oldCapacity, newCapacity);         \
      (array)->capacity = newCapacity;                                         \
    }                                                                          \
                                                                               \
    (buffer)[(array)->count++] = (value);                                      \
  } while (false)

#define HEAP_ARRAY_FREE(array, buffer, type)                                   \
  do {                                                                         \
    FREE_ARRAY(type, (buffer), (array)->capacity);                             \
    ARRAY_INIT((array), (buffer));                                             \
  } while (false)

#define ARRAY_ARENA_PUSH(array, buffer, type, value, arena)                    \
  do {                                                                         \
    if ((array)->capacity < (array)->count + 1) {                              \
      int newCapacity = GROW_CAPACITY((array)->capacity);                      \
      type *newBuffer =                                                        \
          allocateArena((arena), sizeof(type) * newCapacity, alignof(type));   \
                                                                               \
      if (newBuffer == NULL) {                                                 \
        exit(1);                                                               \
      }                                                                        \
                                                                               \
      if ((array)->count > 0) {                                                \
        memcpy(newBuffer, (buffer), sizeof(type) * (array)->count);            \
      }                                                                        \
                                                                               \
      (buffer) = newBuffer;                                                    \
      (array)->capacity = newCapacity;                                         \
    }                                                                          \
                                                                               \
    (buffer)[(array)->count++] = (value);                                      \
  } while (false)

#endif
