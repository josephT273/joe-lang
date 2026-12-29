#include "joe/ast.h"

#include <stdlib.h>

void joe_ast_init(JoeAst *ast) {
    ast->nodes = NULL;
    ast->count = 0;
    ast->capacity = 0;
    ast->root = JOE_AST_NONE;
}

void joe_ast_free(JoeAst *ast) {
    free(ast->nodes);
    ast->nodes = NULL;
    ast->count = 0;
    ast->capacity = 0;
    ast->root = JOE_AST_NONE;
}

JoeAstId joe_ast_add(JoeAst *ast, JoeAstKind kind, JoeSpan span) {
    if (ast->count == ast->capacity) {
        size_t capacity = ast->capacity == 0 ? 64 : ast->capacity * 2;
        JoeAstNode *nodes = realloc(ast->nodes, capacity * sizeof(*nodes));
        if (nodes == NULL) {
            return JOE_AST_NONE;
        }
        ast->nodes = nodes;
        ast->capacity = capacity;
    }
    ast->nodes[ast->count] = (JoeAstNode){
        kind, JOE_TOK_ERROR, JOE_TYPE_UNKNOWN, span,
        joe_span(0, 0), joe_span(0, 0), false,
        JOE_AST_NONE, JOE_AST_NONE
    };
    return (JoeAstId)++ast->count;
}

void joe_ast_append_child(JoeAst *ast, JoeAstId parent, JoeAstId child) {
    if (parent == JOE_AST_NONE || child == JOE_AST_NONE) {
        return;
    }
    JoeAstNode *node = &ast->nodes[parent - 1];
    if (node->first_child == JOE_AST_NONE) {
        node->first_child = child;
        return;
    }
    JoeAstId current = node->first_child;
    while (ast->nodes[current - 1].next_sibling != JOE_AST_NONE) {
        current = ast->nodes[current - 1].next_sibling;
    }
    ast->nodes[current - 1].next_sibling = child;
}
