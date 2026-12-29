#include "joe/token.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const JoeSource *source;
    JoeTokenArray *tokens;
    JoeDiagnosticBag *diagnostics;
    size_t current;
} Lexer;

static const struct {
    const char *text;
    JoeTokenKind kind;
} keywords[] = {
    {"module", JOE_TOK_MODULE}, {"import", JOE_TOK_IMPORT},
    {"as", JOE_TOK_AS}, {"struct", JOE_TOK_STRUCT}, {"enum", JOE_TOK_ENUM},
    {"interface", JOE_TOK_INTERFACE}, {"impl", JOE_TOK_IMPL},
    {"fn", JOE_TOK_FN}, {"const", JOE_TOK_CONST}, {"type", JOE_TOK_TYPE},
    {"let", JOE_TOK_LET}, {"mut", JOE_TOK_MUT}, {"return", JOE_TOK_RETURN},
    {"if", JOE_TOK_IF}, {"else", JOE_TOK_ELSE}, {"match", JOE_TOK_MATCH},
    {"for", JOE_TOK_FOR}, {"while", JOE_TOK_WHILE},
    {"break", JOE_TOK_BREAK}, {"continue", JOE_TOK_CONTINUE},
    {"unsafe", JOE_TOK_UNSAFE}, {"in", JOE_TOK_IN}, {"true", JOE_TOK_TRUE},
    {"false", JOE_TOK_FALSE}
};

static bool at_end(const Lexer *lexer) {
    return lexer->current >= lexer->source->length;
}

static char peek(const Lexer *lexer) {
    return at_end(lexer) ? '\0' : lexer->source->text[lexer->current];
}

static char peek_next(const Lexer *lexer) {
    return lexer->current + 1 >= lexer->source->length ?
        '\0' : lexer->source->text[lexer->current + 1];
}

static char advance(Lexer *lexer) {
    return at_end(lexer) ? '\0' : lexer->source->text[lexer->current++];
}

static void add_token(Lexer *lexer, JoeTokenKind kind, size_t start) {
    if (lexer->tokens->count == lexer->tokens->capacity) {
        size_t capacity = lexer->tokens->capacity == 0 ?
            64 : lexer->tokens->capacity * 2;
        JoeToken *items = realloc(lexer->tokens->items,
                                  capacity * sizeof(*items));
        if (items == NULL) {
            joe_diagnostics_add(lexer->diagnostics, JOE_DIAG_ERROR, "JOE0001",
                                joe_span(start, lexer->current),
                                "out of memory while lexing");
            return;
        }
        lexer->tokens->items = items;
        lexer->tokens->capacity = capacity;
    }
    lexer->tokens->items[lexer->tokens->count++] =
        (JoeToken){kind, joe_span(start, lexer->current)};
}

static bool is_ident_start(char c) {
    return isalpha((unsigned char)c) != 0 || c == '_';
}

static bool is_ident_part(char c) {
    return isalnum((unsigned char)c) != 0 || c == '_';
}

static JoeTokenKind keyword_kind(const char *text, size_t length) {
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); ++i) {
        if (strlen(keywords[i].text) == length &&
            strncmp(keywords[i].text, text, length) == 0) {
            return keywords[i].kind;
        }
    }
    return JOE_TOK_IDENTIFIER;
}

static void lex_identifier(Lexer *lexer, size_t start) {
    while (is_ident_part(peek(lexer))) {
        advance(lexer);
    }
    add_token(lexer, keyword_kind(lexer->source->text + start,
                                  lexer->current - start), start);
}

static void lex_number(Lexer *lexer, size_t start) {
    int base = 10;
    if (lexer->source->text[start] == '0' &&
        (peek(lexer) == 'x' || peek(lexer) == 'X' ||
         peek(lexer) == 'b' || peek(lexer) == 'B' ||
         peek(lexer) == 'o' || peek(lexer) == 'O')) {
        char prefix = advance(lexer);
        base = prefix == 'x' || prefix == 'X' ? 16 :
            prefix == 'b' || prefix == 'B' ? 2 : 8;
    }
    bool has_digit = base == 10;
    while (!at_end(lexer)) {
        char c = peek(lexer);
        bool valid = base == 10 ? isdigit((unsigned char)c) != 0 :
            base == 16 ? isxdigit((unsigned char)c) != 0 :
            base == 8 ? (c >= '0' && c <= '7') :
            (c == '0' || c == '1');
        if (valid) {
            has_digit = true;
            advance(lexer);
        } else if (c == '_') {
            advance(lexer);
        } else {
            break;
        }
    }
    if (!has_digit) {
        joe_diagnostics_add(lexer->diagnostics, JOE_DIAG_ERROR, "JOE1003",
                            joe_span(start, lexer->current),
                            "numeric literal has no digits");
    }
    JoeTokenKind kind = JOE_TOK_INTEGER;
    if (base == 10 && peek(lexer) == '.' &&
        isdigit((unsigned char)peek_next(lexer)) != 0) {
        kind = JOE_TOK_FLOAT;
        advance(lexer);
        while (isdigit((unsigned char)peek(lexer)) != 0) {
            advance(lexer);
        }
    }
    if (is_ident_start(peek(lexer))) {
        while (is_ident_part(peek(lexer)) || peek(lexer) == '_') {
            advance(lexer);
        }
    }
    add_token(lexer, kind, start);
}

static bool valid_escape(char c) {
    return c == 'n' || c == 'r' || c == 't' || c == '0' ||
        c == '\\' || c == '"' || c == '\'' || c == '{' || c == '}';
}

static void lex_quoted(Lexer *lexer, size_t start, char quote,
                       JoeTokenKind kind) {
    bool closed = false;
    while (!at_end(lexer)) {
        char c = advance(lexer);
        if (c == '\\') {
            if (at_end(lexer)) {
                break;
            }
            char escaped = advance(lexer);
            if (!valid_escape(escaped)) {
                joe_diagnostics_add(lexer->diagnostics, JOE_DIAG_ERROR, "JOE1004",
                                    joe_span(lexer->current - 2, lexer->current),
                                    "unknown escape sequence");
            }
        } else if (c == quote) {
            closed = true;
            break;
        } else if (c == '\n' && quote != '`') {
            break;
        }
    }
    if (!closed) {
        joe_diagnostics_add(lexer->diagnostics, JOE_DIAG_ERROR, "JOE1001",
                            joe_span(start, lexer->current),
                            "unterminated literal");
        add_token(lexer, JOE_TOK_ERROR, start);
    } else {
        add_token(lexer, kind, start);
    }
}

static bool valid_utf8(const JoeSource *source, JoeDiagnosticBag *diagnostics) {
    size_t i = 0;
    bool valid = true;
    while (i < source->length) {
        unsigned char c = (unsigned char)source->text[i];
        size_t width = 0;
        unsigned int minimum = 0;
        if (c <= 0x7f) {
            width = 1;
        } else if (c >= 0xc2 && c <= 0xdf) {
            width = 2;
            minimum = 0x80;
        } else if (c >= 0xe0 && c <= 0xef) {
            width = 3;
            minimum = 0x800;
        } else if (c >= 0xf0 && c <= 0xf4) {
            width = 4;
            minimum = 0x10000;
        } else {
            joe_diagnostics_add(diagnostics, JOE_DIAG_ERROR, "JOE1005",
                                joe_span(i, i + 1), "invalid UTF-8 sequence");
            valid = false;
            ++i;
            continue;
        }
        unsigned int codepoint = c & ((1u << (8 - width - 1)) - 1u);
        for (size_t j = 1; j < width; ++j) {
            if (i + j >= source->length ||
                ((unsigned char)source->text[i + j] & 0xc0) != 0x80) {
                joe_diagnostics_add(diagnostics, JOE_DIAG_ERROR, "JOE1005",
                                    joe_span(i, i + j + 1),
                                    "invalid UTF-8 sequence");
                valid = false;
                width = j;
                break;
            }
            codepoint = (codepoint << 6) |
                ((unsigned char)source->text[i + j] & 0x3f);
        }
        if (width > 1 && (codepoint < minimum || codepoint > 0x10ffff ||
                          (codepoint >= 0xd800 && codepoint <= 0xdfff))) {
            joe_diagnostics_add(diagnostics, JOE_DIAG_ERROR, "JOE1005",
                                joe_span(i, i + width),
                                "invalid UTF-8 code point");
            valid = false;
        }
        i += width;
    }
    return valid;
}

static void skip_comment(Lexer *lexer) {
    advance(lexer);
    advance(lexer);
    unsigned depth = 1;
    while (!at_end(lexer) && depth != 0) {
        if (peek(lexer) == '/' && peek_next(lexer) == '*') {
            advance(lexer);
            advance(lexer);
            ++depth;
        } else if (peek(lexer) == '*' && peek_next(lexer) == '/') {
            advance(lexer);
            advance(lexer);
            --depth;
        } else {
            advance(lexer);
        }
    }
    if (depth != 0) {
        joe_diagnostics_add(lexer->diagnostics, JOE_DIAG_ERROR, "JOE1002",
                            joe_span(lexer->current, lexer->current),
                            "unterminated block comment");
    }
}

static bool match(Lexer *lexer, char expected) {
    if (peek(lexer) != expected) {
        return false;
    }
    advance(lexer);
    return true;
}

bool joe_lex(const JoeSource *source, JoeTokenArray *tokens,
             JoeDiagnosticBag *diagnostics) {
    tokens->items = NULL;
    tokens->count = 0;
    tokens->capacity = 0;
    (void)valid_utf8(source, diagnostics);
    Lexer lexer = {source, tokens, diagnostics, 0};
    while (!at_end(&lexer)) {
        while (isspace((unsigned char)peek(&lexer)) != 0) {
            advance(&lexer);
        }
        if (at_end(&lexer)) {
            break;
        }
        size_t start = lexer.current;
        char c = advance(&lexer);
        if (is_ident_start(c)) {
            lex_identifier(&lexer, start);
        } else if (isdigit((unsigned char)c) != 0) {
            lex_number(&lexer, start);
        } else if (c == '"' || c == '\'') {
            lex_quoted(&lexer, start, c,
                       c == '"' ? JOE_TOK_STRING : JOE_TOK_CHAR);
        } else if (c == '/' && peek(&lexer) == '/') {
            while (!at_end(&lexer) && peek(&lexer) != '\n') {
                advance(&lexer);
            }
        } else if (c == '/' && peek(&lexer) == '*') {
            lexer.current = start;
            skip_comment(&lexer);
        } else {
            JoeTokenKind kind = JOE_TOK_ERROR;
            switch (c) {
            case '(': kind = JOE_TOK_LPAREN; break;
            case ')': kind = JOE_TOK_RPAREN; break;
            case '{': kind = JOE_TOK_LBRACE; break;
            case '}': kind = JOE_TOK_RBRACE; break;
            case '[': kind = JOE_TOK_LBRACKET; break;
            case ']': kind = JOE_TOK_RBRACKET; break;
            case ',': kind = JOE_TOK_COMMA; break;
            case '.': kind = JOE_TOK_DOT; break;
            case ':': kind = JOE_TOK_COLON; break;
            case ';': kind = JOE_TOK_SEMICOLON; break;
            case '+': kind = JOE_TOK_PLUS; break;
            case '*': kind = JOE_TOK_STAR; break;
            case '%': kind = JOE_TOK_PERCENT; break;
            case '!': kind = match(&lexer, '=') ?
                JOE_TOK_BANG_EQUAL : JOE_TOK_BANG; break;
            case '&': kind = match(&lexer, '&') ?
                JOE_TOK_AND_AND : JOE_TOK_AMP; break;
            case '|': kind = match(&lexer, '|') ?
                JOE_TOK_OR_OR : JOE_TOK_PIPE; break;
            case '=': kind = match(&lexer, '=') ? JOE_TOK_EQUAL_EQUAL :
                match(&lexer, '>') ? JOE_TOK_FAT_ARROW : JOE_TOK_EQUAL; break;
            case '<': kind = match(&lexer, '=') ?
                JOE_TOK_LESS_EQUAL : JOE_TOK_LESS; break;
            case '>': kind = match(&lexer, '=') ?
                JOE_TOK_GREATER_EQUAL : JOE_TOK_GREATER; break;
            case '-': kind = match(&lexer, '>') ?
                JOE_TOK_ARROW : JOE_TOK_MINUS; break;
            case '/': kind = JOE_TOK_SLASH; break;
            default: break;
            }
            if (kind == JOE_TOK_ERROR) {
                joe_diagnostics_add(diagnostics, JOE_DIAG_ERROR, "JOE1000",
                                    joe_span(start, lexer.current),
                                    "unexpected character");
            }
            add_token(&lexer, kind, start);
        }
    }
    add_token(&lexer, JOE_TOK_EOF, lexer.current);
    return diagnostics->count == 0;
}
