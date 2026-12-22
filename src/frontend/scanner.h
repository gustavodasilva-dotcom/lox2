#ifndef lox2_scanner_h
#define lox2_scanner_h

#include "arena.h"

typedef enum {
  // Single-character tokens.
  TOKEN_LEFT_PAREN,
  TOKEN_RIGHT_PAREN,
  TOKEN_LEFT_BRACE,
  TOKEN_RIGHT_BRACE,
  TOKEN_COMMA,
  TOKEN_DOT,
  TOKEN_MINUS,
  TOKEN_PLUS,
  TOKEN_SEMICOLON,
  TOKEN_SLASH,
  TOKEN_STAR,

  // One or two character tokens.
  TOKEN_BANG,
  TOKEN_BANG_EQUAL,
  TOKEN_EQUAL,
  TOKEN_EQUAL_EQUAL,
  TOKEN_GREATER,
  TOKEN_GREATER_EQUAL,
  TOKEN_LESS,
  TOKEN_LESS_EQUAL,

  // Literals.
  TOKEN_IDENTIFIER,
  TOKEN_STRING_START,
  TOKEN_STRING_END,
  TOKEN_INTERPOLATION_START,
  TOKEN_INTERPOLATION_END,
  TOKEN_STRING_TEXT,
  TOKEN_NUMBER,

  // Keywords.
  TOKEN_AND,
  TOKEN_CLASS,
  TOKEN_ELSE,
  TOKEN_FALSE,
  TOKEN_FOR,
  TOKEN_FUN,
  TOKEN_IF,
  TOKEN_NIL,
  TOKEN_OR,
  TOKEN_PRINT,
  TOKEN_RETURN,
  TOKEN_SUPER,
  TOKEN_THIS,
  TOKEN_TRUE,
  TOKEN_VAR,
  TOKEN_WHILE,

  TOKEN_ERROR,
  TOKEN_EOF
} TokenType;

typedef enum {
  MODE_CODE,
  MODE_STRING_TEXT,
  MODE_INTERPOLATION,
} ScanMode;

typedef struct {
  TokenType type;
  const char *start;
  int length;
  int line;
  int column;
} Token;

typedef struct {
  int count;
  int capacity;
  ScanMode *modes;
} ModeStack;

typedef struct {
  Arena *arena;
  const char *start;
  const char *current;
  int line;
  int column;
  int startLine;
  int startColumn;
  ModeStack modeStack;
} Scanner;

void initScanner(Scanner *scanner, Arena *arena, const char *source);

Token scanToken(Scanner *scanner);

int dumpToken(Token *token, int line);

#endif
