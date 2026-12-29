#ifndef JOE_TOKEN_H
#define JOE_TOKEN_H

#include <stddef.h>
#include "joe/source.h"
#include "joe/diagnostic.h"

typedef enum {
    JOE_TOK_EOF,
    JOE_TOK_ERROR,
    JOE_TOK_IDENTIFIER,
    JOE_TOK_INTEGER,
    JOE_TOK_FLOAT,
    JOE_TOK_STRING,
    JOE_TOK_CHAR,

    JOE_TOK_MODULE, JOE_TOK_IMPORT, JOE_TOK_AS,
    JOE_TOK_STRUCT, JOE_TOK_ENUM, JOE_TOK_INTERFACE, JOE_TOK_IMPL,
    JOE_TOK_FN, JOE_TOK_CONST, JOE_TOK_TYPE,
    JOE_TOK_LET, JOE_TOK_MUT, JOE_TOK_RETURN, JOE_TOK_IF, JOE_TOK_ELSE,
    JOE_TOK_MATCH, JOE_TOK_FOR, JOE_TOK_WHILE, JOE_TOK_BREAK,
    JOE_TOK_CONTINUE, JOE_TOK_UNSAFE, JOE_TOK_IN, JOE_TOK_TRUE, JOE_TOK_FALSE,

    JOE_TOK_LPAREN, JOE_TOK_RPAREN, JOE_TOK_LBRACE, JOE_TOK_RBRACE,
    JOE_TOK_LBRACKET, JOE_TOK_RBRACKET, JOE_TOK_COMMA, JOE_TOK_DOT,
    JOE_TOK_COLON, JOE_TOK_SEMICOLON, JOE_TOK_ARROW, JOE_TOK_FAT_ARROW,
    JOE_TOK_PLUS, JOE_TOK_MINUS, JOE_TOK_STAR, JOE_TOK_SLASH,
    JOE_TOK_PERCENT, JOE_TOK_BANG, JOE_TOK_AMP, JOE_TOK_PIPE,
    JOE_TOK_AND_AND, JOE_TOK_OR_OR, JOE_TOK_EQUAL, JOE_TOK_EQUAL_EQUAL,
    JOE_TOK_BANG_EQUAL, JOE_TOK_LESS, JOE_TOK_LESS_EQUAL,
    JOE_TOK_GREATER, JOE_TOK_GREATER_EQUAL
} JoeTokenKind;

typedef struct {
    JoeTokenKind kind;
    JoeSpan span;
} JoeToken;

typedef struct {
    JoeToken *items;
    size_t count;
    size_t capacity;
} JoeTokenArray;

const char *joe_token_kind_name(JoeTokenKind kind);
void joe_tokens_free(JoeTokenArray *tokens);
bool joe_lex(const JoeSource *source, JoeTokenArray *tokens,
             JoeDiagnosticBag *diagnostics);

#endif
