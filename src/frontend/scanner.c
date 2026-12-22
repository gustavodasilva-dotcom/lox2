#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "array.h"
#include "common.h"
#include "scanner.h"

static void pushMode(ModeStack *modeStack, ScanMode mode, Arena *arena);

static void initModeStack(ModeStack *modeStack, Arena *arena) {
  ARRAY_INIT(modeStack, modeStack->modes);
  pushMode(modeStack, MODE_CODE, arena);
}

static void resetModeStack(ModeStack *modeStack) {
  // Slot 0 is always 'MODE_CODE'.
  modeStack->count = 1;
}

static ScanMode peekMode(ModeStack *modeStack) {
  return modeStack->modes[modeStack->count - 1];
}

static void pushMode(ModeStack *modeStack, ScanMode mode, Arena *arena) {
  ARRAY_ARENA_PUSH(modeStack, modeStack->modes, ScanMode, mode, arena);
}

static void popMode(ModeStack *modeStack) {
  assert(modeStack->count > 1);
  modeStack->count--;
}

void initScanner(Scanner *scanner, Arena *arena, const char *source) {
  scanner->arena = arena;
  scanner->start = source;
  scanner->current = source;
  scanner->line = 1;
  scanner->column = 1;
  scanner->startLine = 1;
  scanner->startColumn = 1;
  initModeStack(&scanner->modeStack, scanner->arena);
}

static bool isAlpha(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool isDigit(char c) { return c >= '0' && c <= '9'; }

static bool isAtEnd(Scanner *scanner) { return *scanner->current == '\0'; }

static char advance(Scanner *scanner) {
  char c = *scanner->current;
  scanner->current++;

  if (c == '\n') {
    scanner->line++;
    scanner->column = 1;
  } else {
    scanner->column++;
  }

  return scanner->current[-1];
}

static char peek(Scanner *scanner) { return *scanner->current; }

static char peekNext(Scanner *scanner) {
  if (isAtEnd(scanner)) {
    return '\0';
  }

  return scanner->current[1];
}

static bool match(Scanner *scanner, char expected) {
  if (isAtEnd(scanner)) {
    return false;
  }

  if (*scanner->current != expected) {
    return false;
  }

  advance(scanner);
  return true;
}

static bool isInterpolationStart(Scanner *scanner) {
  return peek(scanner) == '$' && peekNext(scanner) == '{';
}

static void setTokenLocation(Token *token, int line, int column) {
  token->line = line;
  token->column = column;
}

static Token makeToken(Scanner *scanner, TokenType type) {
  Token token;
  token.type = type;
  token.start = scanner->start;
  token.length = (int)(scanner->current - scanner->start);
  setTokenLocation(&token, scanner->startLine, scanner->startColumn);

  return token;
}

static Token errorToken(Scanner *scanner, const char *message) {
  Token token;
  token.type = TOKEN_ERROR;
  token.start = message;
  token.length = (int)strlen(message);
  setTokenLocation(&token, scanner->startLine, scanner->startColumn);

  return token;
}

static bool skipWhitespace(Scanner *scanner, Token *error) {
  for (;;) {
    char c = peek(scanner);
    switch (c) {
    case ' ':
    case '\r':
    case '\t':
      advance(scanner);
      break;

    case '\n':
      advance(scanner);
      break;

    case '/':
      if (peekNext(scanner) == '/') {
        while (peek(scanner) != '\n' && !isAtEnd(scanner)) {
          advance(scanner);
        }
      } else if (peekNext(scanner) == '*') {
        int startLine = scanner->line;
        int startColumn = scanner->column;

        while (!(peek(scanner) == '*' && peekNext(scanner) == '/') &&
               !isAtEnd(scanner)) {
          advance(scanner);
        }

        if (isAtEnd(scanner)) {
          *error = errorToken(scanner, "Unterminated block comment.");
          setTokenLocation(error, startLine, startColumn);
          return false;
        }

        // The closing '*/'.
        advance(scanner);
        advance(scanner);
      } else {
        return true;
      }
      break;

    default:
      return true;
    }
  }
}

static TokenType checkKeyword(Scanner *scanner, int start, int length,
                              const char *rest, TokenType type) {
  if (scanner->current - scanner->start == start + length &&
      memcmp(scanner->start + start, rest, length) == 0) {
    return type;
  }

  return TOKEN_IDENTIFIER;
}

static TokenType identifierType(Scanner *scanner) {
  switch (scanner->start[0]) {
  case 'a':
    return checkKeyword(scanner, 1, 2, "nd", TOKEN_AND);
  case 'c':
    return checkKeyword(scanner, 1, 4, "lass", TOKEN_CLASS);
  case 'e':
    return checkKeyword(scanner, 1, 3, "lse", TOKEN_ELSE);
  case 'f':
    if (scanner->current - scanner->start > 1) {
      switch (scanner->start[1]) {
      case 'a':
        return checkKeyword(scanner, 2, 3, "lse", TOKEN_FALSE);
      case 'o':
        return checkKeyword(scanner, 2, 1, "r", TOKEN_FOR);
      case 'u':
        return checkKeyword(scanner, 2, 1, "n", TOKEN_FUN);
      }
    }
    break;
  case 'i':
    return checkKeyword(scanner, 1, 1, "f", TOKEN_IF);
  case 'n':
    return checkKeyword(scanner, 1, 2, "il", TOKEN_NIL);
  case 'o':
    return checkKeyword(scanner, 1, 1, "r", TOKEN_OR);
  case 'p':
    return checkKeyword(scanner, 1, 4, "rint", TOKEN_PRINT);
  case 'r':
    return checkKeyword(scanner, 1, 5, "eturn", TOKEN_RETURN);
  case 's':
    return checkKeyword(scanner, 1, 4, "uper", TOKEN_SUPER);
  case 't':
    if (scanner->current - scanner->start > 1) {
      switch (scanner->start[1]) {
      case 'h':
        return checkKeyword(scanner, 2, 2, "is", TOKEN_THIS);
      case 'r':
        return checkKeyword(scanner, 2, 2, "ue", TOKEN_TRUE);
      }
    }
    break;
  case 'v':
    return checkKeyword(scanner, 1, 2, "ar", TOKEN_VAR);
  case 'w':
    return checkKeyword(scanner, 1, 4, "hile", TOKEN_WHILE);
  }

  return TOKEN_IDENTIFIER;
}

static Token identifier(Scanner *scanner) {
  while (isAlpha(peek(scanner)) || isDigit(peek(scanner))) {
    advance(scanner);
  }

  return makeToken(scanner, identifierType(scanner));
}

static Token beginString(Scanner *scanner) {
  pushMode(&scanner->modeStack, MODE_STRING_TEXT, scanner->arena);
  return makeToken(scanner, TOKEN_STRING_START);
}

static Token scanTextString(Scanner *scanner) {
  while (peek(scanner) != '"' && !isAtEnd(scanner)) {
    if (isInterpolationStart(scanner)) {
      return makeToken(scanner, TOKEN_STRING_TEXT);
    }
    advance(scanner);
  }

  return makeToken(scanner, TOKEN_STRING_TEXT);
}

static Token beginInterpolation(Scanner *scanner) {
  // The '$' and '{' characters.
  advance(scanner);
  advance(scanner);

  pushMode(&scanner->modeStack, MODE_INTERPOLATION, scanner->arena);
  return makeToken(scanner, TOKEN_INTERPOLATION_START);
}

static Token number(Scanner *scanner) {
  while (isDigit(peek(scanner))) {
    advance(scanner);
  }

  // Look for a fractional part.
  if (peek(scanner) == '.' && isDigit(peekNext(scanner))) {
    // Consume the '.';
    advance(scanner);

    while (isDigit(peek(scanner))) {
      advance(scanner);
    }
  }

  return makeToken(scanner, TOKEN_NUMBER);
}

Token scanToken(Scanner *scanner) {
  if (peekMode(&scanner->modeStack) != MODE_STRING_TEXT) {
    Token token;
    if (!skipWhitespace(scanner, &token)) {
      resetModeStack(&scanner->modeStack);
      return token;
    }
  }

  scanner->start = scanner->current;
  scanner->startLine = scanner->line;
  scanner->startColumn = scanner->column;

  if (isAtEnd(scanner)) {
    switch (peekMode(&scanner->modeStack)) {
    case MODE_STRING_TEXT:
      resetModeStack(&scanner->modeStack);
      return errorToken(scanner, "Unterminated string.");
    case MODE_INTERPOLATION:
      resetModeStack(&scanner->modeStack);
      return errorToken(scanner, "Expected \"}\" to close interpolation.");
    default:
      return makeToken(scanner, TOKEN_EOF);
    }
  }

  if (peekMode(&scanner->modeStack) == MODE_STRING_TEXT &&
      peek(scanner) != '"') {
    if (isInterpolationStart(scanner)) {
      return beginInterpolation(scanner);
    }
    return scanTextString(scanner);
  }

  char c = advance(scanner);

  if (isAlpha(c)) {
    return identifier(scanner);
  }

  if (isDigit(c)) {
    return number(scanner);
  }

  switch (c) {
  case '(':
    return makeToken(scanner, TOKEN_LEFT_PAREN);
  case ')':
    return makeToken(scanner, TOKEN_RIGHT_PAREN);
  case '{':
    return makeToken(scanner, TOKEN_LEFT_BRACE);
  case '}':
    if (peekMode(&scanner->modeStack) == MODE_INTERPOLATION) {
      popMode(&scanner->modeStack);
      return makeToken(scanner, TOKEN_INTERPOLATION_END);
    }
    return makeToken(scanner, TOKEN_RIGHT_BRACE);
  case ';':
    return makeToken(scanner, TOKEN_SEMICOLON);
  case ',':
    return makeToken(scanner, TOKEN_COMMA);
  case '.':
    return makeToken(scanner, TOKEN_DOT);
  case '-':
    return makeToken(scanner, TOKEN_MINUS);
  case '+':
    return makeToken(scanner, TOKEN_PLUS);
  case '/':
    return makeToken(scanner, TOKEN_SLASH);
  case '*':
    return makeToken(scanner, TOKEN_STAR);
  case '!':
    return makeToken(scanner,
                     match(scanner, '=') ? TOKEN_BANG_EQUAL : TOKEN_BANG);
  case '=':
    return makeToken(scanner,
                     match(scanner, '=') ? TOKEN_EQUAL_EQUAL : TOKEN_EQUAL);
  case '<':
    return makeToken(scanner,
                     match(scanner, '=') ? TOKEN_LESS_EQUAL : TOKEN_LESS);
  case '>':
    return makeToken(scanner,
                     match(scanner, '=') ? TOKEN_GREATER_EQUAL : TOKEN_GREATER);

  case '"':
    if (peekMode(&scanner->modeStack) == MODE_STRING_TEXT) {
      popMode(&scanner->modeStack);
      return makeToken(scanner, TOKEN_STRING_END);
    }
    return beginString(scanner);
  }

  return errorToken(scanner, "Unexpected character.");
}

static const char *tokenTypeName(TokenType type) {
  static const char *names[] = {
      "LEFT_PAREN",
      "RIGHT_PAREN",
      "LEFT_BRACE",
      "RIGHT_BRACE",
      "COMMA",
      "DOT",
      "MINUS",
      "PLUS",
      "SEMICOLON",
      "SLASH",
      "STAR",
      "BANG",
      "BANG_EQUAL",
      "EQUAL",
      "EQUAL_EQUAL",
      "GREATER",
      "GREATER_EQUAL",
      "LESS",
      "LESS_EQUAL",
      "IDENTIFIER",
      "STRING_START",
      "STRING_END",
      "INTERPOLATION_START",
      "INTERPOLATION_END",
      "STRING_TEXT",
      "NUMBER",
      "AND",
      "CLASS",
      "ELSE",
      "FALSE",
      "FOR",
      "FUN",
      "IF",
      "NIL",
      "OR",
      "PRINT",
      "RETURN",
      "SUPER",
      "THIS",
      "TRUE",
      "VAR",
      "WHILE",
      "ERROR",
      "EOF",
  };

  return names[type];
}

int dumpToken(Token *token, int line) {
  if (token->line != line) {
    printf("%4d ", token->line);
    line = token->line;
  } else {
    printf("   | ");
  }
  printf("%3d %-20s ", token->column, tokenTypeName(token->type));

  putchar('\'');
  for (int i = 0; i < token->length; i++) {
    char c = token->start[i];
    if (c == '\n') {
      fputs("\\n", stdout);
    } else {
      putchar(c);
    }
  }
  printf("'\n");

  return line;
}
