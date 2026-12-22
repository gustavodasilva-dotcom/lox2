#include <stdio.h>
#include <stdlib.h>

#include "arena.h"
#include "array.h"
#include "ast.h"

static Expr *newExpr(Arena *arena, ExprType type) {
  Expr *expr = ARENA_NEW(arena, Expr);
  if (expr == NULL) {
    exit(1);
  }

  expr->type = type;
  return expr;
}

static Stmt *newStmt(Arena *arena, StmtType type) {
  Stmt *stmt = ARENA_NEW(arena, Stmt);
  if (stmt == NULL) {
    exit(1);
  }

  stmt->type = type;
  return stmt;
}

void initExprArray(ExprArray *array) { ARRAY_INIT(array, array->items); }

void writeExprArray(ExprArray *array, Expr *expr, Arena *arena) {
  ARRAY_ARENA_PUSH(array, array->items, Expr *, expr, arena);
}

void initStmtArray(StmtArray *array) { ARRAY_INIT(array, array->items); }

void writeStmtArray(StmtArray *array, Stmt *stmt, Arena *arena) {
  ARRAY_ARENA_PUSH(array, array->items, Stmt *, stmt, arena);
}

Identifier newIdentifier(int length, const char *chars) {
  Identifier identifier;
  identifier.length = length;
  identifier.chars = chars;

  return identifier;
}

Expr *newBooleanLiteral(Arena *arena, bool boolean) {
  Expr *expr = newExpr(arena, EXPR_BOOLEAN);
  expr->as.boolean = boolean;

  return expr;
}

Expr *newNilLiteral(Arena *arena) {
  Expr *expr = newExpr(arena, EXPR_NIL);

  return expr;
}

Expr *newNumberLiteral(Arena *arena, double number) {
  Expr *expr = newExpr(arena, EXPR_NUMBER);
  expr->as.number = number;

  return expr;
}

Expr *newStringLiteral(Arena *arena, int length, const char *chars) {
  Expr *expr = newExpr(arena, EXPR_STRING);
  expr->as.string.length = length;
  expr->as.string.chars = chars;

  return expr;
}

Expr *newJoinedStringLiteral(Arena *arena, ExprArray exprs) {
  Expr *expr = newExpr(arena, EXPR_JOINED_STRING);
  expr->as.joinedString.exprs = exprs;

  return expr;
}

Expr *newSuperLiteral(Arena *arena, Identifier method) {
  Expr *expr = newExpr(arena, EXPR_SUPER);
  expr->as.super.method = method;

  return expr;
}

Expr *newThisLiteral(Arena *arena) {
  Expr *expr = newExpr(arena, EXPR_THIS);

  return expr;
}

Expr *newGroupingExpr(Arena *arena, Expr *expression) {
  Expr *expr = newExpr(arena, EXPR_GROUPING);
  expr->as.grouping.expression = expression;

  return expr;
}

Expr *newUnaryExpr(Arena *arena, Token operator, Expr * right) {
  Expr *expr = newExpr(arena, EXPR_UNARY);
  expr->as.unary.operator= operator;
  expr->as.unary.right = right;

  return expr;
}

Expr *newBinaryExpr(Arena *arena, Token operator, Expr * left, Expr *right) {
  Expr *expr = newExpr(arena, EXPR_BINARY);
  expr->as.binary.operator= operator;
  expr->as.binary.left = left;
  expr->as.binary.right = right;

  return expr;
}

Stmt *newExprStmt(Arena *arena, Expr *expr) {
  Stmt *stmt = newStmt(arena, STMT_EXPR);
  stmt->as.expression.expr = expr;

  return stmt;
}

static void printIdentifier(const Identifier *identifier) {
  printf("%.*s", identifier->length, identifier->chars);
}

static void printString(const ExprString *string) {
  putchar('"');
  for (int i = 0; i < string->length; i++) {
    char c = string->chars[i];
    switch (c) {
    case '\n':
      fputs("\\n", stdout);
      break;
    case '\r':
      fputs("\\r", stdout);
      break;
    case '\t':
      fputs("\\t", stdout);
      break;
    case '"':
      fputs("\\\"", stdout);
      break;
    case '\\':
      fputs("\\\\", stdout);
      break;
    default:
      putchar(c);
      break;
    }
  }
  putchar('"');
}

static void printExpr(const Expr *expr) {
  switch (expr->type) {
  case EXPR_BOOLEAN:
    printf("(boolean %s)", AS_BOOLEAN(expr) ? "true" : "false");
    break;

  case EXPR_NIL:
    printf("(nil)");
    break;

  case EXPR_NUMBER:
    printf("(number %.17g)", AS_NUMBER(expr));
    break;

  case EXPR_STRING: {
    const ExprString *string = AS_STRING(&expr);
    fputs("(string ", stdout);
    printString(string);
    putchar(')');
    break;
  }

  case EXPR_JOINED_STRING: {
    const ExprArray array = AS_JOINED_STRING(expr).exprs;
    fputs("(joined-string", stdout);
    for (int i = 0; i < array.count; i++) {
      putchar(' ');
      printExpr(array.items[i]);
    }
    putchar(')');
    break;
  }

  case EXPR_SUPER:
    fputs("(super ", stdout);
    printIdentifier(&AS_SUPER(expr).method);
    putchar(')');
    break;

  case EXPR_THIS:
    printf("(this)");
    break;

  case EXPR_GROUPING:
    fputs("(grouping ", stdout);
    printExpr(AS_GROUPING(expr).expression);
    putchar(')');
    break;

  case EXPR_UNARY: {
    const ExprUnary *unary = AS_UNARY(&expr);
    printf("(unary %.*s ", unary->operator.length, unary->operator.start);
    printExpr(unary->right);
    putchar(')');
    break;
  }

  case EXPR_BINARY: {
    const ExprBinary *binary = AS_BINARY(&expr);
    printf("(binary %.*s ", binary->operator.length, binary->operator.start);
    printExpr(binary->left);
    putchar(' ');
    printExpr(binary->right);
    putchar(')');
    break;
  }
  }
}

static void printStmt(const Stmt *stmt) {
  switch (stmt->type) {
  case STMT_EXPR:
    fputs("(expression ", stdout);
    printExpr(AS_EXPRESSION(stmt).expr);
    putchar(')');
    break;
  }
}

void printStmtArray(const StmtArray *array) {
  for (int i = 0; i < array->count; i++) {
    printStmt(array->items[i]);
    putchar('\n');
  }
}
