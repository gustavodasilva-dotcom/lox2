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
#define AS_VARIABLE(expr) expr->as.variable
#define AS_GROUPING(expr) expr->as.grouping
#define AS_UNARY(expr) expr->as.unary
#define AS_BINARY(expr) expr->as.binary
#define AS_GET(expr) expr->as.get
#define AS_CALL(expr) expr->as.call
#define AS_ASSIGN(expr) expr->as.assign
#define AS_SET(expr) expr->as.set

#define AS_EXPRESSION(stmt) stmt->as.expression

typedef struct Expr Expr;
typedef struct Stmt Stmt;

// Expression nodes

typedef struct {
  int length;
  const char *chars;
} Identifier;

typedef struct {
  int line;
  int column;
} Location;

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
  EXPR_VARIABLE,
  EXPR_GROUPING,
  EXPR_UNARY,
  EXPR_BINARY,
  EXPR_GET,
  EXPR_CALL,
  EXPR_ASSIGN,
  EXPR_SET,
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
  Identifier name;
} ExprVariable;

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

typedef struct {
  Expr *object;
  Identifier name;
} ExprGet;

typedef struct {
  Expr *callee;
  ExprArray arguments;
} ExprCall;

typedef struct {
  Identifier name;
  Expr *value;
} ExprAssign;

typedef struct {
  Expr *object;
  Identifier name;
  Expr *value;
} ExprSet;

struct Expr {
  ExprType type;
  Location location;
  union {
    bool boolean;
    double number;
    ExprString string;
    ExprJoinedString joinedString;
    ExprSuper super;
    ExprThis this;
    ExprVariable variable;
    ExprGrouping grouping;
    ExprUnary unary;
    ExprBinary binary;
    ExprGet get;
    ExprCall call;
    ExprAssign assign;
    ExprSet set;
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
  } as;
};

// Collection functions

void initExprArray(ExprArray *array);

void writeExprArray(ExprArray *array, Expr *expr, Arena *arena);

void initStmtArray(StmtArray *array);

void writeStmtArray(StmtArray *array, Stmt *stmt, Arena *arena);

// Other functions

Location makeLocation(Token token);

Identifier newIdentifier(int length, const char *chars);

// Expression functions

Expr *newBooleanLiteral(Arena *arena, Location location, bool boolean);

Expr *newNilLiteral(Arena *arena, Location location);

Expr *newNumberLiteral(Arena *arena, Location location, double number);

Expr *newStringLiteral(Arena *arena, Location location, int length,
                       const char *chars);

Expr *newJoinedStringLiteral(Arena *arena, Location location, ExprArray exprs);

Expr *newSuperLiteral(Arena *arena, Location location, Identifier method);

Expr *newThisLiteral(Arena *arena, Location location);

Expr *newVariableExpr(Arena *arena, Location location, Identifier name);

Expr *newGroupingExpr(Arena *arena, Location location, Expr *expression);

Expr *newUnaryExpr(Arena *arena, Location location, Token operator,
                   Expr * right);

Expr *newBinaryExpr(Arena *arena, Location location, Token operator,
                    Expr * left, Expr *right);

Expr *newGetExpr(Arena *arena, Location location, Expr *object,
                 Identifier name);

Expr *newCallExpr(Arena *arena, Location location, Expr *callee,
                  ExprArray arguments);

Expr *newAssignExpr(Arena *arena, Location location, Identifier name,
                    Expr *value);

Expr *newSetExpr(Arena *arena, Location location, Expr *object, Identifier name,
                 Expr *value);

// Statement functions

Stmt *newExprStmt(Arena *arena, Expr *expr);

void printStmtArray(const StmtArray *array);

#endif
