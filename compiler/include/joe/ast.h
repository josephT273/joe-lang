#ifndef JOE_AST_H
#define JOE_AST_H

#include <stddef.h>
#include "joe/source.h"
#include "joe/token.h"

typedef enum {
    JOE_AST_ERROR,
    JOE_AST_SOURCE,
    JOE_AST_MODULE,
    JOE_AST_IMPORT,
    JOE_AST_STRUCT,
    JOE_AST_FIELD,
    JOE_AST_ENUM,
    JOE_AST_VARIANT,
    JOE_AST_INTERFACE,
    JOE_AST_IMPL,
    JOE_AST_CONST,
    JOE_AST_TYPE,
    JOE_AST_FN,
    JOE_AST_PARAM,
    JOE_AST_BLOCK,
    JOE_AST_LET,
    JOE_AST_RETURN,
    JOE_AST_EXPR_STMT,
    JOE_AST_BREAK,
    JOE_AST_CONTINUE,
    JOE_AST_WHILE,
    JOE_AST_FOR,
    JOE_AST_UNSAFE,
    JOE_AST_PATTERN,
    JOE_AST_NAME,
    JOE_AST_LITERAL,
    JOE_AST_UNARY,
    JOE_AST_BINARY,
    JOE_AST_CALL,
    JOE_AST_FIELD_ACCESS,
    JOE_AST_INDEX,
    JOE_AST_CONSTRUCTOR,
    JOE_AST_CLOSURE,
    JOE_AST_IF,
    JOE_AST_MATCH,
    JOE_AST_MATCH_ARM,
    JOE_AST_MATCH_GUARD
} JoeAstKind;

typedef unsigned JoeAstId;
#define JOE_AST_NONE ((JoeAstId)0)

typedef enum {
    JOE_TYPE_UNKNOWN,
    JOE_TYPE_ERROR,
    JOE_TYPE_UNIT,
    JOE_TYPE_BOOL,
    JOE_TYPE_CHAR,
    JOE_TYPE_INT,
    JOE_TYPE_FLOAT,
    JOE_TYPE_STRING,
    JOE_TYPE_FUNCTION,
    JOE_TYPE_NAMED,
    JOE_TYPE_REFERENCE
} JoeTypeKind;

typedef struct {
    JoeAstKind kind;
    JoeTokenKind token_kind;
    JoeTypeKind inferred_type;
    JoeSpan span;
    JoeSpan name_span;
    JoeSpan type_span;
    bool mutable_binding;
    JoeAstId first_child;
    JoeAstId next_sibling;
} JoeAstNode;

typedef struct {
    JoeAstNode *nodes;
    size_t count;
    size_t capacity;
    JoeAstId root;
} JoeAst;

void joe_ast_init(JoeAst *ast);
void joe_ast_free(JoeAst *ast);
JoeAstId joe_ast_add(JoeAst *ast, JoeAstKind kind, JoeSpan span);
void joe_ast_append_child(JoeAst *ast, JoeAstId parent, JoeAstId child);

#endif
