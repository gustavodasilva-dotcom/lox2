#include <stdio.h>

#include "arena.h"
#include "common.h"
#include "compiler.h"
#include "debug.h"
#include "memory.h"
#include "vm.h"

static void initStack(Stack *stack) {
  stack->count = 0;
  stack->capacity = 0;
  stack->values = NULL;
}

static void freeStack(Stack *stack, Arena *arena) {
  FREE_ARRAY(Value, stack->values, stack->capacity, arena);
  initStack(stack);
}

void initVM(VM *vm, Arena *arena) {
  vm->arena = arena;

  initStack(&vm->stack);
}

void freeVM(VM *vm) { freeStack(&vm->stack, vm->arena); }

static InterpretResult run(VM *vm) {
#define READ_BYTE() (*vm->ip++)
#define READ_CONSTANT() (vm->chunk->constants.values[READ_BYTE()])

#define BINARY_OP(vm, op)                                                      \
  do {                                                                         \
    double b = pop(&vm->stack);                                                \
    double a = pop(&vm->stack);                                                \
    push(&vm->stack, a op b, vm->arena);                                       \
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
      push(&vm->stack, constant, vm->arena);
      break;
    }
    case OP_CONSTANT_LONG: {
      uint32_t constant =
          ((uint32_t)READ_CONSTANT() << 16 | (uint32_t)READ_CONSTANT() << 8 |
           (uint32_t)READ_CONSTANT());

      push(&vm->stack, constant, vm->arena);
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

InterpretResult interpret(VM *vm, const char *source) {
  compile(source);
  return INTERPRET_OK;
}

void push(Stack *stack, Value value, Arena *arena) {
  if (stack->capacity < stack->count + 1) {
    int oldCapacity = stack->capacity;
    stack->capacity = GROW_CAPACITY(stack->capacity);
    stack->values =
        GROW_ARRAY(Value, stack->values, oldCapacity, stack->capacity, arena);
  }

  stack->values[stack->count] = value;
  stack->count++;
}

Value pop(Stack *stack) { return stack->values[--stack->count]; }
