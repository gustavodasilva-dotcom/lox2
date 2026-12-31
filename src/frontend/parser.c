#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "parser.h"

typedef struct {
  Arguments *arguments;
  Token current;
  Token previous;
  bool hadError;
  bool panicMode;
  int currentLine;
} Parser;

static Token syntheticToken(TokenType type, int line, int column) {
  Token token;
  token.type = type;
  token.start = NULL;
  token.length = 0;
  token.line = line;
  token.column = column;

  return token;
}

static void initParser(Parser *parser, Arguments *arguments) {
  parser->arguments = arguments;
  // Seed the first advance() call with a valid synthetic token.
  parser->current = syntheticToken(TOKEN_EOF, 1, 1);
  parser->previous = parser->current;
  parser->hadError = false;
  parser->panicMode = false;
  parser->currentLine = -1;
}

static void errorAt(Parser *parser, Token *token, const char *message) {
  if (parser->panicMode) {
    return;
  }

  parser->panicMode = true;

  fprintf(stderr, "[%d:%d] Error", token->line, token->column);

  if (token->type == TOKEN_EOF) {
    fprintf(stderr, " at end of input");
  } else if (token->type == TOKEN_ERROR) {
    // Nothing.
  } else {
    fprintf(stderr, " at '%.*s'", token->length, token->start);
  }

  fprintf(stderr, ": %s\n", message);

  parser->hadError = true;
}

static void errorAtCurrent(Parser *parser, const char *message) {
  errorAt(parser, &parser->current, message);
}

static void advance(Parser *parser, Scanner *scanner) {
  parser->previous = parser->current;

  for (;;) {
    parser->current = scanToken(scanner);

    if (parser->arguments->dumpTokens) {
      parser->currentLine = dumpToken(&parser->current, parser->currentLine);
    }

    if (parser->current.type != TOKEN_ERROR) {
      break;
    }

    errorAtCurrent(parser, parser->current.start);
  }
}

static bool check(Parser *parser, TokenType type) {
  return parser->current.type == type;
}

static bool match(Parser *parser, Scanner *scanner, TokenType type) {
  if (!check(parser, type)) {
    return false;
  }

  advance(parser, scanner);

  return true;
}

static void consume(Parser *parser, Scanner *scanner, TokenType type,
                    const char *message) {
  if (check(parser, type)) {
    advance(parser, scanner);
    return;
  }

  errorAtCurrent(parser, message);
}

static bool isAtEnd(Parser *parser) { return check(parser, TOKEN_EOF); }

static Expr *expression(Parser *parser, Scanner *scanner, Arena *arena);

static Expr *string(Parser *parser, Scanner *scanner, Arena *arena) {
  // An empty string has no TOKEN_STRING_TEXT between its delimiters.
  if (match(parser, scanner, TOKEN_STRING_END)) {
    return newStringLiteral(arena, makeLocation(parser->previous), 0,
                            parser->previous.start);
  }

  ExprArray parts;
  initExprArray(&parts);

  bool hasInterpolation = false;

  while (!check(parser, TOKEN_STRING_END) && !isAtEnd(parser)) {
    if (match(parser, scanner, TOKEN_STRING_TEXT)) {
      Token text = parser->previous;
      writeExprArray(
          &parts,
          newStringLiteral(arena, makeLocation(text), text.length, text.start),
          arena);
      continue;
    }

    if (match(parser, scanner, TOKEN_INTERPOLATION_START)) {
      hasInterpolation = true;

      Expr *expr = expression(parser, scanner, arena);
      writeExprArray(&parts, expr, arena);

      consume(parser, scanner, TOKEN_INTERPOLATION_END,
              "Expected '}' after interpolation.");
      continue;
    }

    errorAtCurrent(parser, "Expected string text or interpolation.");
    advance(parser, scanner);
  }

  consume(parser, scanner, TOKEN_STRING_END, "Expected '\"' after string.");

  if (!hasInterpolation) {
    // A nonempty, uninterpolated string consists of a single text part.
    assert(parts.count == 1);
    return parts.items[0];
  }

  return newJoinedStringLiteral(arena, parts.items[0]->location, parts);
}

static Identifier identifierLiteral(Parser *parser) {
  return newIdentifier(parser->previous.length, parser->previous.start);
}

static Expr *super(Parser *parser, Scanner *scanner, Arena *arena) {
  consume(parser, scanner, TOKEN_DOT, "Expected '.' after 'super'.");
  Token dot = parser->previous;

  consume(parser, scanner, TOKEN_IDENTIFIER,
          "Expected superclass method name.");
  Identifier method = identifierLiteral(parser);

  return newSuperLiteral(arena, makeLocation(dot), method);
}

static Expr *grouping(Parser *parser, Scanner *scanner, Arena *arena) {
  Expr *expr = expression(parser, scanner, arena);

  consume(parser, scanner, TOKEN_RIGHT_PAREN, "Expected ')' after expression.");

  return newGroupingExpr(arena, expr->location, expr);
}

static Expr *primary(Parser *parser, Scanner *scanner, Arena *arena) {
  if (match(parser, scanner, TOKEN_FALSE)) {
    return newBooleanLiteral(arena, makeLocation(parser->previous), false);
  }

  if (match(parser, scanner, TOKEN_TRUE)) {
    return newBooleanLiteral(arena, makeLocation(parser->previous), true);
  }

  if (match(parser, scanner, TOKEN_NIL)) {
    return newNilLiteral(arena, makeLocation(parser->previous));
  }

  if (match(parser, scanner, TOKEN_NUMBER)) {
    double number = strtod(parser->previous.start, NULL);
    return newNumberLiteral(arena, makeLocation(parser->previous), number);
  }

  if (match(parser, scanner, TOKEN_STRING_START)) {
    return string(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_SUPER)) {
    return super(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_THIS)) {
    return newThisLiteral(arena, makeLocation(parser->previous));
  }

  if (match(parser, scanner, TOKEN_IDENTIFIER)) {
    Token name = parser->previous;
    return newVariableExpr(arena, makeLocation(name),
                           newIdentifier(name.length, name.start));
  }

  if (match(parser, scanner, TOKEN_LEFT_PAREN)) {
    return grouping(parser, scanner, arena);
  }

  errorAtCurrent(parser, "Expected an expression.");
  return NULL;
}

static Expr *finishCall(Parser *parser, Scanner *scanner, Arena *arena,
                        Expr *callee) {
  ExprArray arguments;
  initExprArray(&arguments);

  if (!check(parser, TOKEN_RIGHT_PAREN)) {
    do {
      if (arguments.count >= 255) {
        errorAtCurrent(parser, "Can't have more than 255 arguments.");
      }

      Expr *expr = expression(parser, scanner, arena);
      writeExprArray(&arguments, expr, arena);
    } while (match(parser, scanner, TOKEN_COMMA));
  }

  consume(parser, scanner, TOKEN_RIGHT_PAREN, "Expected ')' after arguments.");

  return newCallExpr(arena, callee->location, callee, arguments);
}

static Expr *call(Parser *parser, Scanner *scanner, Arena *arena) {
  Expr *expr = primary(parser, scanner, arena);

  while (true) {
    if (match(parser, scanner, TOKEN_LEFT_PAREN)) {
      expr = finishCall(parser, scanner, arena, expr);
    } else if (match(parser, scanner, TOKEN_DOT)) {
      Token dot = parser->previous;

      consume(parser, scanner, TOKEN_IDENTIFIER,
              "Expected a property name after '.'.");
      Token name = parser->previous;

      expr = newGetExpr(arena, makeLocation(dot), expr,
                        newIdentifier(name.length, name.start));
    } else {
      break;
    }
  }

  return expr;
}

static Expr *unary(Parser *parser, Scanner *scanner, Arena *arena) {
  if (match(parser, scanner, TOKEN_BANG) ||
      match(parser, scanner, TOKEN_MINUS)) {
    Token operator= parser->previous;
    Expr *right = unary(parser, scanner, arena);
    return newUnaryExpr(arena, makeLocation(operator), operator, right);
  }

  return call(parser, scanner, arena);
}

static Expr *factor(Parser *parser, Scanner *scanner, Arena *arena) {
  Expr *expr = unary(parser, scanner, arena);

  while (match(parser, scanner, TOKEN_SLASH) ||
         match(parser, scanner, TOKEN_STAR)) {
    Token operator= parser->previous;
    Expr *right = unary(parser, scanner, arena);
    expr = newBinaryExpr(arena, expr->location, operator, expr, right);
  }

  return expr;
}

static Expr *term(Parser *parser, Scanner *scanner, Arena *arena) {
  Expr *expr = factor(parser, scanner, arena);

  while (match(parser, scanner, TOKEN_MINUS) ||
         match(parser, scanner, TOKEN_PLUS)) {
    Token operator= parser->previous;
    Expr *right = factor(parser, scanner, arena);
    expr = newBinaryExpr(arena, expr->location, operator, expr, right);
  }

  return expr;
}

static Expr *comparison(Parser *parser, Scanner *scanner, Arena *arena) {
  Expr *expr = term(parser, scanner, arena);

  while (match(parser, scanner, TOKEN_GREATER) ||
         match(parser, scanner, TOKEN_GREATER_EQUAL) ||
         match(parser, scanner, TOKEN_LESS) ||
         match(parser, scanner, TOKEN_LESS_EQUAL)) {
    Token operator= parser->previous;
    Expr *right = term(parser, scanner, arena);
    expr = newBinaryExpr(arena, expr->location, operator, expr, right);
  }

  return expr;
}

static Expr *equality(Parser *parser, Scanner *scanner, Arena *arena) {
  Expr *expr = comparison(parser, scanner, arena);

  while (match(parser, scanner, TOKEN_BANG_EQUAL) ||
         match(parser, scanner, TOKEN_EQUAL_EQUAL)) {
    Token operator= parser->previous;
    Expr *right = comparison(parser, scanner, arena);
    expr = newBinaryExpr(arena, expr->location, operator, expr, right);
  }

  return expr;
}

static Expr * and (Parser * parser, Scanner *scanner, Arena *arena) {
  Expr *expr = equality(parser, scanner, arena);

  while (match(parser, scanner, TOKEN_AND)) {
    Token operator= parser->previous;
    Expr *right = equality(parser, scanner, arena);
    expr = newBinaryExpr(arena, expr->location, operator, expr, right);
  }

  return expr;
}

static Expr * or (Parser * parser, Scanner *scanner, Arena *arena) {
  Expr *expr = and(parser, scanner, arena);

  while (match(parser, scanner, TOKEN_OR)) {
    Token operator= parser->previous;
    Expr *right = and(parser, scanner, arena);
    expr = newBinaryExpr(arena, expr->location, operator, expr, right);
  }

  return expr;
}

static Expr *assignment(Parser *parser, Scanner *scanner, Arena *arena) {
  Expr *expr = or (parser, scanner, arena);

  if (match(parser, scanner, TOKEN_EQUAL)) {
    Expr *value = assignment(parser, scanner, arena);

    switch (expr->type) {
    case EXPR_VARIABLE: {
      Identifier name = AS_VARIABLE_EXPR(expr).name;
      return newAssignExpr(arena, expr->location, name, value);
    }

    case EXPR_GET: {
      Identifier name = AS_GET(expr).name;
      return newSetExpr(arena, expr->location, expr, name, value);
    }

    default:
      errorAtCurrent(parser, "Invalid assignment target.");
    }
  }

  return expr;
}

static Expr *expression(Parser *parser, Scanner *scanner, Arena *arena) {
  return assignment(parser, scanner, arena);
}

static Stmt *declaration(Parser *parser, Scanner *scanner, Arena *arena);

static bool isDeclarationBoundary(TokenType type) {
  switch (type) {
  case TOKEN_CLASS:
  case TOKEN_FUN:
  case TOKEN_VAR:
  case TOKEN_FOR:
  case TOKEN_IF:
  case TOKEN_WHILE:
  case TOKEN_PRINT:
  case TOKEN_RETURN:
    return true;

  default:
    return false;
  }
}

static void synchronizeBlock(Parser *parser, Scanner *scanner) {
  // Reset panic mode.
  parser->panicMode = false;

  // Forward-progress invariant.
  advance(parser, scanner);

  int braceDepth = 0;

  while (!isAtEnd(parser)) {
    if (parser->previous.type == TOKEN_SEMICOLON) {
      return;
    }

    if (check(parser, TOKEN_RIGHT_BRACE)) {
      if (braceDepth == 0) {
        // This closes the owning block; leave it for block();
        return;
      }

      braceDepth--;
      advance(parser, scanner);
      continue;
    }

    if (check(parser, TOKEN_LEFT_BRACE)) {
      braceDepth++;
      advance(parser, scanner);
      continue;
    }

    // Synchronization boundaries only apply at block declaration level.
    if (braceDepth == 0 && isDeclarationBoundary(parser->current.type)) {
      return;
    }

    advance(parser, scanner);
  }
}

static StmtArray block(Parser *parser, Scanner *scanner, Arena *arena) {
  StmtArray statements;
  initStmtArray(&statements);

  while (!check(parser, TOKEN_RIGHT_BRACE) && !isAtEnd(parser)) {
    Stmt *stmt = declaration(parser, scanner, arena);
    if (parser->panicMode) {
      synchronizeBlock(parser, scanner);
    } else {
      writeStmtArray(&statements, stmt, arena);
    }
  }

  consume(parser, scanner, TOKEN_RIGHT_BRACE, "Expected '}' after block.");

  return statements;
}

static char *formatMessage(Arena *arena, const char *format, const char *kind) {
  size_t messageLength = (size_t)snprintf(NULL, 0, format, kind) + 1;
  char *message = allocateArena(arena, messageLength, alignof(char));
  snprintf(message, messageLength, format, kind);
  return message;
}

static Stmt *function(Parser *parser, Scanner *scanner, Arena *arena,
                      const char *kind) {
  Location location = makeLocation(parser->previous);

  consume(parser, scanner, TOKEN_IDENTIFIER,
          formatMessage(arena, "Expected %s name.", kind));
  Identifier name =
      newIdentifier(parser->previous.length, parser->previous.start);

  consume(parser, scanner, TOKEN_LEFT_PAREN,
          formatMessage(arena, "Expected '(' after %s name.", kind));

  IdentifierArray parameters;
  initIdentifierArray(&parameters);

  if (!check(parser, TOKEN_RIGHT_PAREN)) {
    do {
      if (parameters.count >= 255) {
        errorAtCurrent(parser, "Can't have more than 255 parameters.");
      }

      consume(parser, scanner, TOKEN_IDENTIFIER, "Expected a parameter name.");
      Identifier identifier =
          newIdentifier(parser->previous.length, parser->previous.start);

      writeIdentifierArray(&parameters, identifier, arena);
    } while (match(parser, scanner, TOKEN_COMMA));
  }

  consume(parser, scanner, TOKEN_RIGHT_PAREN,
          formatMessage(arena, "Expected ')' after parameters.", kind));

  consume(parser, scanner, TOKEN_LEFT_BRACE,
          formatMessage(arena, "Expected '{' before %s body.", kind));

  StmtArray body = block(parser, scanner, arena);

  return newFunctionStmt(arena, location, name, parameters, body);
}

static void synchronizeClass(Parser *parser, Scanner *scanner) {
  // Reset panic mode.
  parser->panicMode = false;

  int braceDepth = 0;

  while (!isAtEnd(parser)) {
    if (check(parser, TOKEN_RIGHT_BRACE)) {
      if (braceDepth == 0) {
        // This closes the owning class; leave it for classDeclaration();
        return;
      }

      braceDepth--;
      advance(parser, scanner);
      continue;
    }

    if (check(parser, TOKEN_LEFT_BRACE)) {
      braceDepth++;
      advance(parser, scanner);
      continue;
    }

    // Synchronization boundaries only apply at class-member level.
    if (braceDepth == 0 && parser->current.type == TOKEN_FUN) {
      return;
    }

    advance(parser, scanner);
  }
}

static Stmt *classDeclaration(Parser *parser, Scanner *scanner, Arena *arena) {
  Location location = makeLocation(parser->previous);

  consume(parser, scanner, TOKEN_IDENTIFIER, "Expected a class name.");
  Identifier name =
      newIdentifier(parser->previous.length, parser->previous.start);

  Expr *superclass = NULL;
  if (match(parser, scanner, TOKEN_LESS)) {
    consume(parser, scanner, TOKEN_IDENTIFIER, "Expected a superclass name.");
    superclass = newVariableExpr(
        arena, location,
        newIdentifier(parser->previous.length, parser->previous.start));
  }

  consume(parser, scanner, TOKEN_LEFT_BRACE, "Expected '{' before class body.");

  StmtArray methods;
  initStmtArray(&methods);

  while (!check(parser, TOKEN_RIGHT_BRACE) && !isAtEnd(parser)) {
    if (match(parser, scanner, TOKEN_FUN)) {
      Stmt *method = function(parser, scanner, arena, "method");
      writeStmtArray(&methods, method, arena);
    } else {
      errorAtCurrent(parser, "Expected a method declaration.");
      synchronizeClass(parser, scanner);
    }
  }

  consume(parser, scanner, TOKEN_RIGHT_BRACE, "Expected '}' after class body.");

  return newClassStmt(arena, location, name, superclass, methods);
}

static Stmt *varDeclaration(Parser *parser, Scanner *scanner, Arena *arena) {
  Location location = makeLocation(parser->previous);

  consume(parser, scanner, TOKEN_IDENTIFIER, "Expected a variable name.");
  Identifier name =
      newIdentifier(parser->previous.length, parser->previous.start);

  Expr *initializer = NULL;
  if (match(parser, scanner, TOKEN_EQUAL)) {
    initializer = expression(parser, scanner, arena);
  }

  consume(parser, scanner, TOKEN_SEMICOLON,
          "Expected ';' after variable declaration.");

  return newVariableStmt(arena, location, name, initializer);
}

static Stmt *expressionStatement(Parser *parser, Scanner *scanner,
                                 Arena *arena) {
  Expr *expr = expression(parser, scanner, arena);
  if (expr == NULL) {
    return NULL;
  }
  consume(parser, scanner, TOKEN_SEMICOLON, "Expected ';' after expression.");

  return newExprStmt(arena, expr->location, expr);
}

static Stmt *statement(Parser *parser, Scanner *scanner, Arena *arena);

static Stmt *forStatement(Parser *parser, Scanner *scanner, Arena *arena) {
  Location location = makeLocation(parser->previous);

  consume(parser, scanner, TOKEN_LEFT_PAREN, "Expected '(' after 'for'.");

  Stmt *initializer;
  if (match(parser, scanner, TOKEN_SEMICOLON)) {
    initializer = NULL;
  } else if (match(parser, scanner, TOKEN_VAR)) {
    initializer = varDeclaration(parser, scanner, arena);
  } else {
    initializer = expressionStatement(parser, scanner, arena);
  }

  Expr *condition = NULL;
  if (!check(parser, TOKEN_SEMICOLON)) {
    condition = expression(parser, scanner, arena);
  }
  consume(parser, scanner, TOKEN_SEMICOLON,
          "Expected ';' after loop condition.");

  Expr *increment = NULL;
  if (!check(parser, TOKEN_RIGHT_PAREN)) {
    increment = expression(parser, scanner, arena);
  }
  consume(parser, scanner, TOKEN_RIGHT_PAREN,
          "Expected ')' after for clauses.");

  Stmt *body = statement(parser, scanner, arena);

  if (body == NULL) {
    return NULL;
  }

  // Desugar increment.
  if (increment != NULL) {
    StmtArray statements;
    initStmtArray(&statements);

    writeStmtArray(&statements, body, arena);
    writeStmtArray(&statements,
                   newExprStmt(arena, increment->location, increment), arena);

    body = newBlockStmt(arena, body->location, statements);
  }

  // Desugar condition.
  if (condition == NULL) {
    // Default missing condition to 'true'.
    condition = newBooleanLiteral(arena, location, true);
  }
  body = newWhileStmt(arena, location, condition, body);

  // Desugar initializer.
  if (initializer != NULL) {
    StmtArray statements;
    initStmtArray(&statements);

    writeStmtArray(&statements, initializer, arena);
    writeStmtArray(&statements, body, arena);

    body = newBlockStmt(arena, initializer->location, statements);
  }

  return body;
}

static Stmt *ifStatement(Parser *parser, Scanner *scanner, Arena *arena) {
  Location location = makeLocation(parser->previous);

  consume(parser, scanner, TOKEN_LEFT_PAREN, "Expected '(' after 'if'.");

  Expr *condition = expression(parser, scanner, arena);
  consume(parser, scanner, TOKEN_RIGHT_PAREN,
          "Expected ')' after if condition.");

  Stmt *thenBranch = statement(parser, scanner, arena);
  Stmt *elseBranch = NULL;
  if (match(parser, scanner, TOKEN_ELSE)) {
    elseBranch = statement(parser, scanner, arena);
  }

  return newIfStmt(arena, location, condition, thenBranch, elseBranch);
}

static Stmt *printStatement(Parser *parser, Scanner *scanner, Arena *arena) {
  Location location = makeLocation(parser->previous);

  Expr *value = expression(parser, scanner, arena);
  consume(parser, scanner, TOKEN_SEMICOLON, "Expected ';' after value.");

  return newPrintStmt(arena, location, value);
}

static Stmt *returnStatement(Parser *parser, Scanner *scanner, Arena *arena) {
  Location location = makeLocation(parser->previous);

  Expr *value = NULL;
  if (!check(parser, TOKEN_SEMICOLON)) {
    value = expression(parser, scanner, arena);
  }
  consume(parser, scanner, TOKEN_SEMICOLON, "Expected ';' after return value.");

  return newReturnStmt(arena, location, value);
}

static Stmt *whileStatement(Parser *parser, Scanner *scanner, Arena *arena) {
  Location location = makeLocation(parser->previous);

  consume(parser, scanner, TOKEN_LEFT_PAREN, "Expected '(' after 'while'.");
  Expr *condition = expression(parser, scanner, arena);
  consume(parser, scanner, TOKEN_RIGHT_PAREN, "Expected ')' after condition.");

  Stmt *body = statement(parser, scanner, arena);

  return newWhileStmt(arena, location, condition, body);
}

static Stmt *statement(Parser *parser, Scanner *scanner, Arena *arena) {
  if (match(parser, scanner, TOKEN_FOR)) {
    return forStatement(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_IF)) {
    return ifStatement(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_PRINT)) {
    return printStatement(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_RETURN)) {
    return returnStatement(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_WHILE)) {
    return whileStatement(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_LEFT_BRACE)) {
    Location location = makeLocation(parser->previous);
    return newBlockStmt(arena, location, block(parser, scanner, arena));
  }

  return expressionStatement(parser, scanner, arena);
}

static Stmt *declaration(Parser *parser, Scanner *scanner, Arena *arena) {
  if (match(parser, scanner, TOKEN_CLASS)) {
    return classDeclaration(parser, scanner, arena);
  }

  if (match(parser, scanner, TOKEN_FUN)) {
    return function(parser, scanner, arena, "function");
  }

  if (match(parser, scanner, TOKEN_VAR)) {
    return varDeclaration(parser, scanner, arena);
  }

  return statement(parser, scanner, arena);
}

static void synchronizeTopLevel(Parser *parser, Scanner *scanner) {
  // Reset panic mode.
  parser->panicMode = false;

  // Forward-progress invariant.
  advance(parser, scanner);

  while (!isAtEnd(parser)) {
    if (parser->previous.type == TOKEN_SEMICOLON) {
      return;
    }

    if (isDeclarationBoundary(parser->current.type)) {
      return;
    }

    advance(parser, scanner);
  }
}

void parse(const char *source, Arena *arena, Arguments *arguments) {
  Parser parser;
  initParser(&parser, arguments);

  Scanner scanner;
  initScanner(&scanner, arena, source);

  StmtArray stmtArray;
  initStmtArray(&stmtArray);

  // Consume the first token.
  if (arguments->dumpTokens) {
    puts("== tokens ==");
  }
  advance(&parser, &scanner);

  while (!isAtEnd(&parser)) {
    Stmt *stmt = declaration(&parser, &scanner, arena);
    if (parser.panicMode) {
      synchronizeTopLevel(&parser, &scanner);
    } else {
      writeStmtArray(&stmtArray, stmt, arena);
    }
  }

  if (!parser.hadError && arguments->dumpAst) {
    if (arguments->dumpTokens) {
      putchar('\n');
    }
    puts("== ast ==");
    printStmtArray(&stmtArray);
  }
}
