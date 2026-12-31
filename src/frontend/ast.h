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
#define AS_VARIABLE_EXPR(expr) expr->as.variable
#define AS_GROUPING(expr) expr->as.grouping
#define AS_UNARY(expr) expr->as.unary
#define AS_BINARY(expr) expr->as.binary
#define AS_GET(expr) expr->as.get
#define AS_CALL(expr) expr->as.call
#define AS_ASSIGN(expr) expr->as.assign
#define AS_SET(expr) expr->as.set

#define AS_CLASS(stmt) stmt->as.class
#define AS_FUNCTION(stmt) stmt->as.function
#define AS_VARIABLE_STMT(stmt) stmt->as.variable
#define AS_EXPRESSION(stmt) stmt->as.expression
#define AS_BLOCK(stmt) stmt->as.block
#define AS_WHILE(stmt) stmt->as.whileStmt
#define AS_IF(stmt) stmt->as.ifStmt
#define AS_PRINT(stmt) stmt->as.print
#define AS_RETURN(stmt) stmt->as.returnStmt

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
  Identifier *items;
} IdentifierArray;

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
  STMT_CLASS,
  STMT_FUNCTION,
  STMT_VARIABLE,
  STMT_BLOCK,
  STMT_EXPR,
  STMT_WHILE,
  STMT_IF,
  STMT_PRINT,
  STMT_RETURN,
} StmtType;

typedef struct {
  Identifier name;
  Expr *superclass;
  StmtArray methods;
} StmtClass;

typedef struct {
  Identifier name;
  IdentifierArray parameters;
  StmtArray body;
} StmtFunction;

typedef struct {
  Identifier name;
  Expr *initializer;
} StmtVariable;

typedef struct {
  Expr *expr;
} StmtExpr;

typedef struct {
  StmtArray statements;
} StmtBlock;

typedef struct {
  Expr *condition;
  Stmt *body;
} StmtWhile;

typedef struct {
  Expr *condition;
  Stmt *thenBranch;
  Stmt *elseBranch;
} StmtIf;

typedef struct {
  Expr *value;
} StmtPrint;

typedef struct {
  Expr *value;
} StmtReturn;

struct Stmt {
  StmtType type;
  Location location;
  union {
    StmtClass class;
    StmtFunction function;
    StmtVariable variable;
    StmtBlock block;
    StmtExpr expression;
    StmtWhile whileStmt;
    StmtIf ifStmt;
    StmtPrint print;
    StmtReturn returnStmt;
  } as;
};

// Collection functions

void initIdentifierArray(IdentifierArray *array);

void writeIdentifierArray(IdentifierArray *array, Identifier identifier,
                          Arena *arena);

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

Stmt *newClassStmt(Arena *arena, Location location, Identifier name,
                   Expr *superclass, StmtArray methods);

Stmt *newFunctionStmt(Arena *arena, Location location, Identifier name,
                      IdentifierArray parameters, StmtArray body);

Stmt *newVariableStmt(Arena *arena, Location location, Identifier name,
                      Expr *initializer);

Stmt *newBlockStmt(Arena *arena, Location location, StmtArray statements);

Stmt *newExprStmt(Arena *arena, Location location, Expr *expr);

Stmt *newWhileStmt(Arena *arena, Location location, Expr *condition,
                   Stmt *body);

Stmt *newIfStmt(Arena *arena, Location location, Expr *condition,
                Stmt *thenBranch, Stmt *elseBranch);

Stmt *newPrintStmt(Arena *arena, Location location, Expr *value);

Stmt *newReturnStmt(Arena *arena, Location location, Expr *value);

void printStmtArray(const StmtArray *array);

#endif
