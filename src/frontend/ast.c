#include <stdio.h>
#include <stdlib.h>

#include "arena.h"
#include "array.h"
#include "ast.h"

static Expr *newExpr(Arena *arena, ExprType type, Location location) {
  Expr *expr = ARENA_NEW(arena, Expr);
  if (expr == NULL) {
    exit(1);
  }

  expr->type = type;
  expr->location = location;
  return expr;
}

static Stmt *newStmt(Arena *arena, StmtType type, Location location) {
  Stmt *stmt = ARENA_NEW(arena, Stmt);
  if (stmt == NULL) {
    exit(1);
  }

  stmt->type = type;
  stmt->location = location;
  return stmt;
}

void initIdentifierArray(IdentifierArray *array) {
  ARRAY_INIT(array, array->items);
}

void writeIdentifierArray(IdentifierArray *array, Identifier identifier,
                          Arena *arena) {
  ARRAY_ARENA_PUSH(array, array->items, Identifier, identifier, arena);
}

void initExprArray(ExprArray *array) { ARRAY_INIT(array, array->items); }

void writeExprArray(ExprArray *array, Expr *expr, Arena *arena) {
  ARRAY_ARENA_PUSH(array, array->items, Expr *, expr, arena);
}

void initStmtArray(StmtArray *array) { ARRAY_INIT(array, array->items); }

void writeStmtArray(StmtArray *array, Stmt *stmt, Arena *arena) {
  ARRAY_ARENA_PUSH(array, array->items, Stmt *, stmt, arena);
}

Location makeLocation(Token token) {
  Location location;
  location.line = token.line;
  location.column = token.column;

  return location;
}

Identifier newIdentifier(int length, const char *chars) {
  Identifier identifier;
  identifier.length = length;
  identifier.chars = chars;

  return identifier;
}

Expr *newBooleanLiteral(Arena *arena, Location location, bool boolean) {
  Expr *expr = newExpr(arena, EXPR_BOOLEAN, location);
  expr->as.boolean = boolean;

  return expr;
}

Expr *newNilLiteral(Arena *arena, Location location) {
  Expr *expr = newExpr(arena, EXPR_NIL, location);

  return expr;
}

Expr *newNumberLiteral(Arena *arena, Location location, double number) {
  Expr *expr = newExpr(arena, EXPR_NUMBER, location);
  expr->as.number = number;

  return expr;
}

Expr *newStringLiteral(Arena *arena, Location location, int length,
                       const char *chars) {
  Expr *expr = newExpr(arena, EXPR_STRING, location);
  expr->as.string.length = length;
  expr->as.string.chars = chars;

  return expr;
}

Expr *newJoinedStringLiteral(Arena *arena, Location location, ExprArray exprs) {
  Expr *expr = newExpr(arena, EXPR_JOINED_STRING, location);
  expr->as.joinedString.exprs = exprs;

  return expr;
}

Expr *newSuperLiteral(Arena *arena, Location location, Identifier method) {
  Expr *expr = newExpr(arena, EXPR_SUPER, location);
  expr->as.super.method = method;

  return expr;
}

Expr *newThisLiteral(Arena *arena, Location location) {
  Expr *expr = newExpr(arena, EXPR_THIS, location);

  return expr;
}

Expr *newVariableExpr(Arena *arena, Location location, Identifier name) {
  Expr *expr = newExpr(arena, EXPR_VARIABLE, location);
  expr->as.variable.name = name;

  return expr;
}

Expr *newGroupingExpr(Arena *arena, Location location, Expr *expression) {
  Expr *expr = newExpr(arena, EXPR_GROUPING, location);
  expr->as.grouping.expression = expression;

  return expr;
}

Expr *newUnaryExpr(Arena *arena, Location location, Token operator,
                   Expr * right) {
  Expr *expr = newExpr(arena, EXPR_UNARY, location);
  expr->as.unary.operator= operator;
  expr->as.unary.right = right;

  return expr;
}

Expr *newBinaryExpr(Arena *arena, Location location, Token operator,
                    Expr * left, Expr *right) {
  Expr *expr = newExpr(arena, EXPR_BINARY, location);
  expr->as.binary.operator= operator;
  expr->as.binary.left = left;
  expr->as.binary.right = right;

  return expr;
}

Expr *newGetExpr(Arena *arena, Location location, Expr *object,
                 Identifier name) {
  Expr *expr = newExpr(arena, EXPR_GET, location);
  expr->as.get.object = object;
  expr->as.get.name = name;

  return expr;
}

Expr *newCallExpr(Arena *arena, Location location, Expr *callee,
                  ExprArray arguments) {
  Expr *expr = newExpr(arena, EXPR_CALL, location);
  expr->as.call.callee = callee;
  expr->as.call.arguments = arguments;

  return expr;
}

Expr *newAssignExpr(Arena *arena, Location location, Identifier name,
                    Expr *value) {
  Expr *expr = newExpr(arena, EXPR_ASSIGN, location);
  expr->as.assign.name = name;
  expr->as.assign.value = value;

  return expr;
}

Expr *newSetExpr(Arena *arena, Location location, Expr *object, Identifier name,
                 Expr *value) {
  Expr *expr = newExpr(arena, EXPR_SET, location);
  expr->as.set.object = object;
  expr->as.set.name = name;
  expr->as.set.value = value;

  return expr;
}

Stmt *newClassStmt(Arena *arena, Location location, Identifier name,
                   Expr *superclass, StmtArray methods) {
  Stmt *stmt = newStmt(arena, STMT_CLASS, location);
  stmt->as.class.name = name;
  stmt->as.class.superclass = superclass;
  stmt->as.class.methods = methods;

  return stmt;
}

Stmt *newFunctionStmt(Arena *arena, Location location, Identifier name,
                      IdentifierArray parameters, StmtArray body) {
  Stmt *stmt = newStmt(arena, STMT_FUNCTION, location);
  stmt->as.function.name = name;
  stmt->as.function.parameters = parameters;
  stmt->as.function.body = body;

  return stmt;
}

Stmt *newVariableStmt(Arena *arena, Location location, Identifier name,
                      Expr *initializer) {
  Stmt *stmt = newStmt(arena, STMT_VARIABLE, location);
  stmt->as.variable.name = name;
  stmt->as.variable.initializer = initializer;

  return stmt;
}

Stmt *newBlockStmt(Arena *arena, Location location, StmtArray statements) {
  Stmt *stmt = newStmt(arena, STMT_BLOCK, location);
  stmt->as.block.statements = statements;

  return stmt;
}

Stmt *newExprStmt(Arena *arena, Location location, Expr *expr) {
  Stmt *stmt = newStmt(arena, STMT_EXPR, location);
  stmt->as.expression.expr = expr;

  return stmt;
}

Stmt *newWhileStmt(Arena *arena, Location location, Expr *condition,
                   Stmt *body) {
  Stmt *stmt = newStmt(arena, STMT_WHILE, location);
  stmt->as.whileStmt.condition = condition;
  stmt->as.whileStmt.body = body;

  return stmt;
}

Stmt *newIfStmt(Arena *arena, Location location, Expr *condition,
                Stmt *thenBranch, Stmt *elseBranch) {
  Stmt *stmt = newStmt(arena, STMT_IF, location);
  stmt->as.ifStmt.condition = condition;
  stmt->as.ifStmt.thenBranch = thenBranch;
  stmt->as.ifStmt.elseBranch = elseBranch;

  return stmt;
}

Stmt *newPrintStmt(Arena *arena, Location location, Expr *value) {
  Stmt *stmt = newStmt(arena, STMT_PRINT, location);
  stmt->as.print.value = value;

  return stmt;
}

Stmt *newReturnStmt(Arena *arena, Location location, Expr *value) {
  Stmt *stmt = newStmt(arena, STMT_RETURN, location);
  stmt->as.returnStmt.value = value;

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

static void printToken(const Token *token) {
  printf("%.*s", token->length, token->start);
}

static void printExpr(const Expr *expr);

static void printExprArray(const char *name, const ExprArray *array) {
  printf("(%s", name);
  for (int i = 0; i < array->count; i++) {
    putchar(' ');
    printExpr(array->items[i]);
  }
  putchar(')');
}

static void printExpr(const Expr *expr) {
  switch (expr->type) {
  case EXPR_BOOLEAN:
    printf("(boolean %s)", AS_BOOLEAN(expr) ? "true" : "false");
    break;

  case EXPR_NIL:
    fputs("(nil)", stdout);
    break;

  case EXPR_NUMBER:
    printf("(number %.17g)", AS_NUMBER(expr));
    break;

  case EXPR_STRING: {
    const ExprString *string = &AS_STRING(expr);
    fputs("(string ", stdout);
    printString(string);
    putchar(')');
    break;
  }

  case EXPR_JOINED_STRING:
    printExprArray("joined-string", &AS_JOINED_STRING(expr).exprs);
    break;

  case EXPR_SUPER:
    fputs("(super ", stdout);
    printIdentifier(&AS_SUPER(expr).method);
    putchar(')');
    break;

  case EXPR_THIS:
    fputs("(this)", stdout);
    break;

  case EXPR_VARIABLE: {
    const ExprVariable *variable = &AS_VARIABLE_EXPR(expr);
    fputs("(variable ", stdout);
    printIdentifier(&variable->name);
    putchar(')');
    break;
  }

  case EXPR_GROUPING: {
    const ExprGrouping *grouping = &AS_GROUPING(expr);
    fputs("(grouping ", stdout);
    printExpr(grouping->expression);
    putchar(')');
    break;
  }

  case EXPR_UNARY: {
    const ExprUnary *unary = &AS_UNARY(expr);
    fputs("(unary ", stdout);
    printToken(&unary->operator);
    putchar(' ');
    printExpr(unary->right);
    putchar(')');
    break;
  }

  case EXPR_BINARY: {
    const ExprBinary *binary = &AS_BINARY(expr);
    fputs("(binary ", stdout);
    printToken(&binary->operator);
    putchar(' ');
    printExpr(binary->left);
    putchar(' ');
    printExpr(binary->right);
    putchar(')');
    break;
  }

  case EXPR_GET: {
    const ExprGet *get = &AS_GET(expr);
    fputs("(get ", stdout);
    printExpr(get->object);
    putchar(' ');
    printIdentifier(&get->name);
    putchar(')');
    break;
  }

  case EXPR_CALL: {
    const ExprCall *call = &AS_CALL(expr);
    fputs("(call ", stdout);
    printExpr(call->callee);
    putchar(' ');
    printExprArray("arguments", &call->arguments);
    putchar(')');
    break;
  }

  case EXPR_ASSIGN: {
    const ExprAssign *assign = &AS_ASSIGN(expr);
    fputs("(assign ", stdout);
    printIdentifier(&assign->name);
    putchar(' ');
    printExpr(assign->value);
    putchar(')');
    break;
  }

  case EXPR_SET: {
    const ExprSet *set = &AS_SET(expr);
    fputs("(set ", stdout);
    printExpr(set->object);
    putchar(' ');
    printIdentifier(&set->name);
    putchar(' ');
    printExpr(set->value);
    putchar(')');
    break;
  }
  }
}

static void printStmt(const Stmt *stmt) {
  switch (stmt->type) {
  case STMT_CLASS: {
    const StmtClass *class = &AS_CLASS(stmt);
    fputs("(class ", stdout);
    printIdentifier(&class->name);
    if (class->superclass != NULL) {
      fputs(" (superclass ", stdout);
      printExpr(class->superclass);
      putchar(')');
    }
    fputs(" (body", stdout);
    const StmtArray *methods = &class->methods;
    for (int i = 0; i < methods->count; i++) {
      putchar(' ');
      printStmt(methods->items[i]);
    }
    fputs("))", stdout);
    break;
  }

  case STMT_FUNCTION: {
    const StmtFunction *function = &AS_FUNCTION(stmt);
    fputs("(function ", stdout);
    printIdentifier(&function->name);
    fputs(" (parameters", stdout);
    const IdentifierArray *parameters = &function->parameters;
    for (int i = 0; i < parameters->count; i++) {
      putchar(' ');
      printIdentifier(&parameters->items[i]);
    }
    fputs(") (body", stdout);
    const StmtArray *body = &function->body;
    for (int i = 0; i < body->count; i++) {
      putchar(' ');
      printStmt(body->items[i]);
    }
    fputs("))", stdout);
    break;
  }

  case STMT_VARIABLE: {
    const StmtVariable *variable = &AS_VARIABLE_STMT(stmt);
    fputs("(variable ", stdout);
    printIdentifier(&variable->name);
    putchar(' ');
    if (variable->initializer != NULL) {
      printExpr(variable->initializer);
    }
    putchar(')');
    break;
  }

  case STMT_BLOCK: {
    fputs("(block", stdout);
    const StmtArray *statements = &AS_BLOCK(stmt).statements;
    for (int i = 0; i < statements->count; i++) {
      putchar(' ');
      printStmt(statements->items[i]);
    }
    putchar(')');
    break;
  }

  case STMT_EXPR:
    fputs("(expression ", stdout);
    printExpr(AS_EXPRESSION(stmt).expr);
    putchar(')');
    break;

  case STMT_WHILE: {
    const StmtWhile *whileLoop = &AS_WHILE(stmt);
    fputs("(while ", stdout);
    printExpr(whileLoop->condition);
    putchar(' ');
    printStmt(whileLoop->body);
    putchar(')');
    break;
  }

  case STMT_IF: {
    const StmtIf *ifStmt = &AS_IF(stmt);
    fputs("(if ", stdout);
    printExpr(ifStmt->condition);
    putchar(' ');
    printStmt(ifStmt->thenBranch);
    if (ifStmt->elseBranch != NULL) {
      putchar(' ');
      printStmt(ifStmt->elseBranch);
    }
    putchar(')');
    break;
  }

  case STMT_PRINT:
    fputs("(print ", stdout);
    printExpr(AS_PRINT(stmt).value);
    putchar(')');
    break;

  case STMT_RETURN: {
    const StmtReturn *returnStmt = &AS_RETURN(stmt);
    fputs("(return", stdout);
    if (returnStmt->value != NULL) {
      putchar(' ');
      printExpr(returnStmt->value);
    }
    putchar(')');
    break;
  }
  }
}

void printStmtArray(const StmtArray *array) {
  for (int i = 0; i < array->count; i++) {
    printStmt(array->items[i]);
    putchar('\n');
  }
}
