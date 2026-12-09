#ifndef lox2_vm_h
#define lox2_vm_h

#include "chunk.h"
#include "value.h"

typedef struct {
  int count;
  int capacity;
  Value *values;
} Stack;

typedef struct {
  Chunk *chunk;
  uint8_t *ip;
  Arena *arena;
  Stack stack; // TODO: research just-in-time compilation and register-based VMs
               // as an alternative to a stack-based VM.
} VM;

typedef enum {
  INTERPRET_OK,
  INTERPRET_COMPILE_ERROR,
  INTERPRET_RUNTIME_ERROR
} InterpretResult;

void initVM(VM *vm, Arena *arena);

void freeVM(VM *vm);

InterpretResult interpret(VM *vm, const char *source);

void push(Stack *stack, Value value, Arena *arena);

Value pop(Stack *stack);

#endif
