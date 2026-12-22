#ifndef lox2_ast_h
#define lox2_ast_h

#include "arena.h"
#include "common.h"
#include "scanner.h"

#define AS_BOOLEAN(expr) expr->as.boolean
#define AS_NUMBER(expr) expr->as.number
#define AS_STRING(expr) expr->as.string
#define AS_JOINED_STRING(expr) expr->as.joinedString
#define AS_SUPER(expr) expr->as.super
#define AS_THIS(expr) expr->as.this
#define AS_GROUPING(expr) expr->as.grouping
#define AS_UNARY(expr) expr->as.unary
#define AS_BINARY(expr) expr->as.binary

#define AS_EXPRESSION(stmt) stmt->as.expression

typedef struct Expr Expr;
typedef struct Stmt Stmt;

// Expression nodes

typedef struct {
  int length;
  const char *chars;
} Identifier;

typedef struct {
  int count;
  int capacity;
  Expr **items;
} ExprArray;

typedef enum {
  EXPR_BOOLEAN,
  EXPR_NIL,
  EXPR_NUMBER,
  EXPR_STRING,
  EXPR_JOINED_STRING,
  EXPR_SUPER,
  EXPR_THIS,
  EXPR_GROUPING,
  EXPR_UNARY,
  EXPR_BINARY,
} ExprType;

typedef struct {
  int length;
  const char *chars;
} ExprString;

typedef struct {
  ExprArray exprs;
} ExprJoinedString;

typedef struct {
  Identifier method;
} ExprSuper;

typedef struct {
  Identifier keyword;
} ExprThis;

typedef struct {
  Expr *expression;
} ExprGrouping;

typedef struct {
  Token operator;
  Expr *right;
} ExprUnary;

typedef struct {
  Token operator;
  Expr *left;
  Expr *right;
} ExprBinary;

struct Expr {
  ExprType type;
  union {
    bool boolean;
    double number;
    ExprString string;
    ExprJoinedString joinedString;
    ExprSuper super;
    ExprThis this;
    ExprGrouping grouping;
    ExprUnary unary;
    ExprBinary binary;
  } as;
};

// Statement nodes

typedef struct {
  int count;
  int capacity;
  Stmt **items;
} StmtArray;

typedef enum {
  STMT_EXPR,
} StmtType;

typedef struct {
  Expr *expr;
} StmtExpr;

struct Stmt {
  StmtType type;
  union {
    StmtExpr expression;
  } as
};

// Collection functions

void initExprArray(ExprArray *array);

void writeExprArray(ExprArray *array, Expr *expr, Arena *arena);

void initStmtArray(StmtArray *array);

void writeStmtArray(StmtArray *array, Stmt *stmt, Arena *arena);

// Identifier functions

Identifier newIdentifier(int length, const char *chars);

// Expression functions

Expr *newBooleanLiteral(Arena *arena, bool boolean);

Expr *newNilLiteral(Arena *arena);

Expr *newNumberLiteral(Arena *arena, double number);

Expr *newStringLiteral(Arena *arena, int length, const char *chars);

Expr *newJoinedStringLiteral(Arena *arena, ExprArray exprs);

Expr *newSuperLiteral(Arena *arena, Identifier method);

Expr *newThisLiteral(Arena *arena);

Expr *newGroupingExpr(Arena *arena, Expr *expression);

Expr *newUnaryExpr(Arena *arena, Token operator, Expr * right);

Expr *newBinaryExpr(Arena *arena, Token operator, Expr * left, Expr *right);

// Statement functions

Stmt *newExprStmt(Arena *arena, Expr *expr);

void printStmtArray(const StmtArray *array);

#endif
