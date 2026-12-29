#include "joe/token.h"

#include <stdlib.h>

const char *joe_token_kind_name(JoeTokenKind kind) {
    switch (kind) {
    case JOE_TOK_EOF: return "end of file";
    case JOE_TOK_ERROR: return "invalid token";
    case JOE_TOK_IDENTIFIER: return "identifier";
    case JOE_TOK_INTEGER: return "integer";
    case JOE_TOK_FLOAT: return "float";
    case JOE_TOK_STRING: return "string";
    case JOE_TOK_CHAR: return "character";
    case JOE_TOK_MODULE: return "module";
    case JOE_TOK_IMPORT: return "import";
    case JOE_TOK_AS: return "as";
    case JOE_TOK_STRUCT: return "struct";
    case JOE_TOK_ENUM: return "enum";
    case JOE_TOK_INTERFACE: return "interface";
    case JOE_TOK_IMPL: return "impl";
    case JOE_TOK_FN: return "fn";
    case JOE_TOK_CONST: return "const";
    case JOE_TOK_TYPE: return "type";
    case JOE_TOK_LET: return "let";
    case JOE_TOK_MUT: return "mut";
    case JOE_TOK_RETURN: return "return";
    case JOE_TOK_IF: return "if";
    case JOE_TOK_ELSE: return "else";
    case JOE_TOK_MATCH: return "match";
    case JOE_TOK_FOR: return "for";
    case JOE_TOK_WHILE: return "while";
    case JOE_TOK_BREAK: return "break";
    case JOE_TOK_CONTINUE: return "continue";
    case JOE_TOK_UNSAFE: return "unsafe";
    case JOE_TOK_IN: return "in";
    case JOE_TOK_TRUE: return "true";
    case JOE_TOK_FALSE: return "false";
    case JOE_TOK_LPAREN: return "(";
    case JOE_TOK_RPAREN: return ")";
    case JOE_TOK_LBRACE: return "{";
    case JOE_TOK_RBRACE: return "}";
    case JOE_TOK_LBRACKET: return "[";
    case JOE_TOK_RBRACKET: return "]";
    case JOE_TOK_COMMA: return ",";
    case JOE_TOK_DOT: return ".";
    case JOE_TOK_COLON: return ":";
    case JOE_TOK_SEMICOLON: return ";";
    case JOE_TOK_ARROW: return "->";
    case JOE_TOK_FAT_ARROW: return "=>";
    case JOE_TOK_PLUS: return "+";
    case JOE_TOK_MINUS: return "-";
    case JOE_TOK_STAR: return "*";
    case JOE_TOK_SLASH: return "/";
    case JOE_TOK_PERCENT: return "%";
    case JOE_TOK_BANG: return "!";
    case JOE_TOK_AMP: return "&";
    case JOE_TOK_PIPE: return "|";
    case JOE_TOK_AND_AND: return "&&";
    case JOE_TOK_OR_OR: return "||";
    case JOE_TOK_EQUAL: return "=";
    case JOE_TOK_EQUAL_EQUAL: return "==";
    case JOE_TOK_BANG_EQUAL: return "!=";
    case JOE_TOK_LESS: return "<";
    case JOE_TOK_LESS_EQUAL: return "<=";
    case JOE_TOK_GREATER: return ">";
    case JOE_TOK_GREATER_EQUAL: return ">=";
    }
    return "unknown token";
}

void joe_tokens_free(JoeTokenArray *tokens) {
    free(tokens->items);
    tokens->items = NULL;
    tokens->count = 0;
    tokens->capacity = 0;
}
