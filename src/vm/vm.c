#include <stdio.h>

#include "arena.h"
#include "array.h"
#include "common.h"
#include "compiler.h"
#include "debug.h"
#include "vm.h"

static void initStack(Stack *stack) { ARRAY_INIT(stack, stack->values); }

static void freeStack(Stack *stack) {
  HEAP_ARRAY_FREE(stack, stack->values, Value);
}

void initVM(VM *vm) {
  vm->chunk = NULL;
  vm->ip = NULL;
  initStack(&vm->stack);
}

void freeVM(VM *vm) {
  freeStack(&vm->stack);
  initVM(vm);
}

static InterpretResult run(VM *vm) {
#define READ_BYTE() (*vm->ip++)
#define READ_CONSTANT() (vm->chunk->constants.values[READ_BYTE()])

#define BINARY_OP(vm, op)                                                      \
  do {                                                                         \
    double b = pop(&vm->stack);                                                \
    double a = pop(&vm->stack);                                                \
    push(&vm->stack, a op b);                                                  \
  } while (false)

  // TODO: research "direct threaded code" for dispatching.
  for (;;) {
#ifdef DEBUG_TRACE_EXECUTION
    printf("          ");
    for (int i = 0; i < vm->stack.count; i++) {
      printf("[ ");
      printValue(vm->stack.values[i]);
      printf(" ]");
    }
    printf("\n");
    disassembleInstruction(vm->chunk, (int)(vm->ip - vm->chunk->code));
#endif

    uint8_t instruction;
    switch (instruction = READ_BYTE()) {
    case OP_CONSTANT: {
      Value constant = READ_CONSTANT();
      push(&vm->stack, constant);
      break;
    }
    case OP_CONSTANT_LONG: {
      uint32_t constant =
          ((uint32_t)READ_CONSTANT() << 16 | (uint32_t)READ_CONSTANT() << 8 |
           (uint32_t)READ_CONSTANT());

      push(&vm->stack, constant);
      break;
    }
    case OP_ADD:
      BINARY_OP(vm, +);
      break;
    case OP_SUBTRACT:
      BINARY_OP(vm, -);
      break;
    case OP_MULTIPLY:
      BINARY_OP(vm, *);
      break;
    case OP_DIVIDE:
      BINARY_OP(vm, /);
      break;
    case OP_NEGATE: {
      // Negate the value in place on the stack.
      int offset = vm->stack.count - 1;
      vm->stack.values[offset] = -vm->stack.values[offset];
      break;
    }
    case OP_RETURN: {
      printValue(pop(&vm->stack));
      printf("\n");
      return INTERPRET_OK;
    }
    }
  }

#undef READ_BYTE
#undef READ_CONSTANT
#undef BINARY_OP
}

InterpretResult interpret(VM *vm, const char *source, Arguments *arguments) {
  Chunk chunk;
  initChunk(&chunk);

  if (!compile(source, &chunk, arguments)) {
    freeChunk(&chunk);
    return INTERPRET_COMPILE_ERROR;
  }

  vm->chunk = &chunk;
  vm->ip = vm->chunk->code;

  freeChunk(&chunk);
  return INTERPRET_OK;
}

void push(Stack *stack, Value value) {
  HEAP_ARRAY_PUSH(stack, stack->values, Value, value);
}

Value pop(Stack *stack) { return stack->values[--stack->count]; }
