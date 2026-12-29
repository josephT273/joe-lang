#include "joe/parser.h"

#include <stdbool.h>

typedef struct {
    const JoeSource *source;
    const JoeTokenArray *tokens;
    JoeAst *ast;
    JoeDiagnosticBag *diagnostics;
    size_t current;
    bool suppress_constructor;
} Parser;

static const JoeToken *peek(const Parser *parser) {
    return &parser->tokens->items[parser->current];
}

static const JoeToken *previous(const Parser *parser) {
    return &parser->tokens->items[parser->current - 1];
}

static bool check(const Parser *parser, JoeTokenKind kind) {
    return peek(parser)->kind == kind;
}

static bool at_end(const Parser *parser) {
    return check(parser, JOE_TOK_EOF);
}

static const JoeToken *advance(Parser *parser) {
    if (!at_end(parser)) {
        ++parser->current;
    }
    return previous(parser);
}

static bool match(Parser *parser, JoeTokenKind kind) {
    if (!check(parser, kind)) {
        return false;
    }
    advance(parser);
    return true;
}

static void error_at(Parser *parser, JoeSpan span, const char *code,
                     const char *message) {
    joe_diagnostics_add(parser->diagnostics, JOE_DIAG_ERROR, code, span,
                        message);
}

static void error_current(Parser *parser, const char *code,
                          const char *message) {
    error_at(parser, peek(parser)->span, code, message);
}

static bool expect(Parser *parser, JoeTokenKind kind, const char *message) {
    if (match(parser, kind)) {
        return true;
    }
    error_current(parser, "JOE2000", message);
    return false;
}

static JoeAstId node(Parser *parser, JoeAstKind kind, JoeSpan span) {
    JoeAstId id = joe_ast_add(parser->ast, kind, span);
    if (id == JOE_AST_NONE) {
        error_current(parser, "JOE0001", "out of memory while building AST");
    }
    return id;
}

static void child(Parser *parser, JoeAstId parent, JoeAstId value) {
    joe_ast_append_child(parser->ast, parent, value);
}

static JoeSpan join(JoeSpan first, JoeSpan last) {
    return joe_span(first.start, last.end);
}

static void synchronize(Parser *parser) {
    while (!at_end(parser) && !check(parser, JOE_TOK_FN) &&
           !check(parser, JOE_TOK_STRUCT) && !check(parser, JOE_TOK_IMPORT) &&
           !check(parser, JOE_TOK_MODULE) && !check(parser, JOE_TOK_ENUM) &&
           !check(parser, JOE_TOK_INTERFACE) && !check(parser, JOE_TOK_IMPL) &&
           !check(parser, JOE_TOK_CONST) && !check(parser, JOE_TOK_TYPE) &&
           !check(parser, JOE_TOK_RBRACE)) {
        advance(parser);
    }
}

static JoeAstId parse_expression(Parser *parser, int minimum_precedence);
static JoeAstId parse_block(Parser *parser);
static JoeAstId parse_pattern(Parser *parser);

static void parse_type(Parser *parser) {
    if (match(parser, JOE_TOK_AMP)) {
        (void)match(parser, JOE_TOK_MUT);
        parse_type(parser);
        return;
    }
    if (match(parser, JOE_TOK_STAR)) {
        parse_type(parser);
        return;
    }
    if (match(parser, JOE_TOK_LBRACKET)) {
        parse_type(parser);
        if (match(parser, JOE_TOK_SEMICOLON)) {
            expect(parser, JOE_TOK_INTEGER, "expected array length");
        }
        expect(parser, JOE_TOK_RBRACKET, "expected ']' after type");
        return;
    }
    if (match(parser, JOE_TOK_FN)) {
        expect(parser, JOE_TOK_LPAREN, "expected '(' in function type");
        while (!check(parser, JOE_TOK_RPAREN) && !at_end(parser)) {
            parse_type(parser);
            if (!match(parser, JOE_TOK_COMMA)) {
                break;
            }
        }
        expect(parser, JOE_TOK_RPAREN, "expected ')' in function type");
        if (match(parser, JOE_TOK_ARROW)) {
            parse_type(parser);
        }
        return;
    }
    if (match(parser, JOE_TOK_IDENTIFIER)) {
        while (match(parser, JOE_TOK_DOT)) {
            expect(parser, JOE_TOK_IDENTIFIER, "expected type path segment");
        }
        if (match(parser, JOE_TOK_LESS)) {
            do {
                parse_type(parser);
            } while (match(parser, JOE_TOK_COMMA));
            expect(parser, JOE_TOK_GREATER, "expected '>' after type arguments");
        }
        return;
    }
    error_current(parser, "JOE2001", "expected a type");
}

static JoeSpan parse_type_span(Parser *parser) {
    JoeSpan start = peek(parser)->span;
    parse_type(parser);
    JoeSpan end = previous(parser)->span;
    return join(start, end);
}

static void parse_type_parameters(Parser *parser) {
    if (!match(parser, JOE_TOK_LESS)) {
        return;
    }
    do {
        expect(parser, JOE_TOK_IDENTIFIER, "expected generic parameter name");
    } while (match(parser, JOE_TOK_COMMA));
    expect(parser, JOE_TOK_GREATER, "expected '>' after generic parameters");
}

static void parse_parameter_list(Parser *parser, JoeAstId owner) {
    expect(parser, JOE_TOK_LPAREN, "expected '(' before parameters");
    while (!check(parser, JOE_TOK_RPAREN) && !at_end(parser)) {
        const JoeToken *param_start = peek(parser);
        expect(parser, JOE_TOK_IDENTIFIER, "expected parameter name");
        expect(parser, JOE_TOK_COLON, "expected ':' after parameter name");
        JoeSpan type_span = parse_type_span(parser);
        JoeAstId parameter = node(parser, JOE_AST_PARAM, param_start->span);
        parser->ast->nodes[parameter - 1].name_span = param_start->span;
        parser->ast->nodes[parameter - 1].type_span = type_span;
        child(parser, owner, parameter);
        if (!match(parser, JOE_TOK_COMMA)) {
            break;
        }
    }
    expect(parser, JOE_TOK_RPAREN, "expected ')' after parameters");
}

static JoeAstId parse_pattern(Parser *parser) {
    const JoeToken *start = peek(parser);
    JoeAstId pattern = node(parser, JOE_AST_PATTERN, start->span);
    if (match(parser, JOE_TOK_LPAREN)) {
        while (!check(parser, JOE_TOK_RPAREN) && !at_end(parser)) {
            child(parser, pattern, parse_pattern(parser));
            if (!match(parser, JOE_TOK_COMMA)) {
                break;
            }
        }
        expect(parser, JOE_TOK_RPAREN, "expected ')' after tuple pattern");
    } else if (match(parser, JOE_TOK_LBRACE)) {
        while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
            child(parser, pattern, parse_pattern(parser));
            if (match(parser, JOE_TOK_COLON)) {
                child(parser, pattern, parse_pattern(parser));
            }
            if (!match(parser, JOE_TOK_COMMA)) {
                break;
            }
        }
        expect(parser, JOE_TOK_RBRACE, "expected '}' after record pattern");
    } else if (match(parser, JOE_TOK_IDENTIFIER) ||
               match(parser, JOE_TOK_INTEGER) ||
               match(parser, JOE_TOK_STRING) ||
               match(parser, JOE_TOK_CHAR) ||
               match(parser, JOE_TOK_TRUE) ||
               match(parser, JOE_TOK_FALSE)) {
        parser->ast->nodes[pattern - 1].token_kind = start->kind;
        while (match(parser, JOE_TOK_DOT)) {
            expect(parser, JOE_TOK_IDENTIFIER, "expected path pattern segment");
        }
        if (match(parser, JOE_TOK_LPAREN)) {
            while (!check(parser, JOE_TOK_RPAREN) && !at_end(parser)) {
                child(parser, pattern, parse_pattern(parser));
                if (!match(parser, JOE_TOK_COMMA)) {
                    break;
                }
            }
            expect(parser, JOE_TOK_RPAREN, "expected ')' after pattern");
        }
    } else {
        error_current(parser, "JOE2010", "expected a match pattern");
        if (!at_end(parser)) {
            advance(parser);
        }
    }
    return pattern;
}

static JoeAstId parse_primary(Parser *parser) {
    const JoeToken *start = peek(parser);
    if (match(parser, JOE_TOK_IDENTIFIER) || match(parser, JOE_TOK_INTEGER) ||
        match(parser, JOE_TOK_FLOAT) || match(parser, JOE_TOK_STRING) ||
        match(parser, JOE_TOK_CHAR) || match(parser, JOE_TOK_TRUE) ||
        match(parser, JOE_TOK_FALSE)) {
        JoeAstKind kind = start->kind == JOE_TOK_IDENTIFIER ?
            JOE_AST_NAME : JOE_AST_LITERAL;
        JoeAstId value = node(parser, kind, previous(parser)->span);
        parser->ast->nodes[value - 1].token_kind = start->kind;
        if (kind == JOE_AST_NAME && !parser->suppress_constructor &&
            match(parser, JOE_TOK_LBRACE)) {
            JoeAstId constructor = node(parser, JOE_AST_CONSTRUCTOR, start->span);
            child(parser, constructor, value);
            while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
                const JoeToken *field_start = peek(parser);
                expect(parser, JOE_TOK_IDENTIFIER, "expected constructor field");
                expect(parser, JOE_TOK_COLON, "expected ':' after field");
                JoeAstId field = node(parser, JOE_AST_FIELD, field_start->span);
                parser->ast->nodes[field - 1].name_span = field_start->span;
                child(parser, field, parse_expression(parser, 0));
                child(parser, constructor, field);
                if (!match(parser, JOE_TOK_COMMA)) {
                    break;
                }
            }
            expect(parser, JOE_TOK_RBRACE,
                   "expected '}' after constructor fields");
            parser->ast->nodes[constructor - 1].span =
                join(start->span, previous(parser)->span);
            return constructor;
        }
        return value;
    }
    if (match(parser, JOE_TOK_LPAREN)) {
        JoeAstId value = parse_expression(parser, 0);
        expect(parser, JOE_TOK_RPAREN, "expected ')' after expression");
        return value;
    }
    if (match(parser, JOE_TOK_LBRACE)) {
        JoeAstId block = node(parser, JOE_AST_BLOCK, start->span);
        while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
            JoeAstId statement = parse_expression(parser, 0);
            if (statement != JOE_AST_NONE) {
                child(parser, block, statement);
            }
            (void)match(parser, JOE_TOK_SEMICOLON);
        }
        if (expect(parser, JOE_TOK_RBRACE, "expected '}' after block")) {
            parser->ast->nodes[block - 1].span =
                join(start->span, previous(parser)->span);
        }
        return block;
    }
    if (match(parser, JOE_TOK_PIPE)) {
        JoeAstId closure = node(parser, JOE_AST_CLOSURE, start->span);
        while (!check(parser, JOE_TOK_PIPE) && !at_end(parser)) {
            const JoeToken *param_start = peek(parser);
            expect(parser, JOE_TOK_IDENTIFIER, "expected closure parameter");
            if (match(parser, JOE_TOK_COLON)) {
                parse_type(parser);
            }
            child(parser, closure, node(parser, JOE_AST_PARAM,
                                        param_start->span));
            if (!match(parser, JOE_TOK_COMMA)) {
                break;
            }
        }
        expect(parser, JOE_TOK_PIPE, "expected '|' after closure parameters");
        child(parser, closure, parse_expression(parser, 0));
        return closure;
    }
    if (match(parser, JOE_TOK_IF)) {
        JoeAstId conditional = node(parser, JOE_AST_IF, start->span);
        child(parser, conditional, parse_expression(parser, 0));
        child(parser, conditional, parse_block(parser));
        if (match(parser, JOE_TOK_ELSE)) {
            if (check(parser, JOE_TOK_IF)) {
                child(parser, conditional, parse_primary(parser));
            } else {
                child(parser, conditional, parse_block(parser));
            }
        }
        return conditional;
    }
    if (match(parser, JOE_TOK_MATCH)) {
        JoeAstId match_node = node(parser, JOE_AST_MATCH, start->span);
        bool previous_suppress = parser->suppress_constructor;
        parser->suppress_constructor = true;
        child(parser, match_node, parse_expression(parser, 0));
        parser->suppress_constructor = previous_suppress;
        expect(parser, JOE_TOK_LBRACE, "expected '{' after match expression");
        while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
            const JoeToken *arm_start = peek(parser);
            JoeAstId arm = node(parser, JOE_AST_MATCH_ARM, arm_start->span);
            child(parser, arm, parse_pattern(parser));
            if (match(parser, JOE_TOK_IF)) {
                JoeAstId guard = node(parser, JOE_AST_MATCH_GUARD,
                                      previous(parser)->span);
                child(parser, guard, parse_expression(parser, 0));
                child(parser, arm, guard);
            }
            expect(parser, JOE_TOK_FAT_ARROW, "expected '=>' in match arm");
            child(parser, arm, parse_expression(parser, 0));
            child(parser, match_node, arm);
            (void)match(parser, JOE_TOK_COMMA);
        }
        expect(parser, JOE_TOK_RBRACE, "expected '}' after match arms");
        return match_node;
    }
    error_current(parser, "JOE2002", "expected an expression");
    if (!at_end(parser)) {
        advance(parser);
    }
    return node(parser, JOE_AST_ERROR, start->span);
}

static JoeAstId parse_postfix(Parser *parser) {
    JoeAstId left = parse_primary(parser);
    while (left != JOE_AST_NONE) {
        if (match(parser, JOE_TOK_LPAREN)) {
            JoeSpan start = parser->ast->nodes[left - 1].span;
            JoeAstId call = node(parser, JOE_AST_CALL, start);
            child(parser, call, left);
            while (!check(parser, JOE_TOK_RPAREN) && !at_end(parser)) {
                child(parser, call, parse_expression(parser, 0));
                if (!match(parser, JOE_TOK_COMMA)) {
                    break;
                }
            }
            expect(parser, JOE_TOK_RPAREN, "expected ')' after arguments");
            parser->ast->nodes[call - 1].span =
                join(start, previous(parser)->span);
            left = call;
        } else if (match(parser, JOE_TOK_DOT)) {
            const JoeToken *field = peek(parser);
            expect(parser, JOE_TOK_IDENTIFIER, "expected field name after '.'");
            JoeAstId access = node(parser, JOE_AST_FIELD_ACCESS,
                                   join(parser->ast->nodes[left - 1].span,
                                        field->span));
            child(parser, access, left);
            left = access;
        } else if (match(parser, JOE_TOK_LBRACKET)) {
            JoeAstId index = node(parser, JOE_AST_INDEX,
                                  parser->ast->nodes[left - 1].span);
            child(parser, index, left);
            child(parser, index, parse_expression(parser, 0));
            expect(parser, JOE_TOK_RBRACKET, "expected ']' after index");
            left = index;
        } else {
            break;
        }
    }
    return left;
}

static int precedence(JoeTokenKind kind) {
    switch (kind) {
    case JOE_TOK_EQUAL: return 1;
    case JOE_TOK_OR_OR: return 2;
    case JOE_TOK_AND_AND: return 3;
    case JOE_TOK_EQUAL_EQUAL:
    case JOE_TOK_BANG_EQUAL: return 4;
    case JOE_TOK_LESS:
    case JOE_TOK_LESS_EQUAL:
    case JOE_TOK_GREATER:
    case JOE_TOK_GREATER_EQUAL: return 5;
    case JOE_TOK_PLUS:
    case JOE_TOK_MINUS: return 6;
    case JOE_TOK_STAR:
    case JOE_TOK_SLASH:
    case JOE_TOK_PERCENT: return 7;
    default: return 0;
    }
}

static JoeAstId parse_expression(Parser *parser, int minimum_precedence) {
    JoeAstId left;
    if (match(parser, JOE_TOK_BANG) || match(parser, JOE_TOK_MINUS) ||
        match(parser, JOE_TOK_AMP) || match(parser, JOE_TOK_STAR)) {
        const JoeToken *operator = previous(parser);
        JoeAstId unary = node(parser, JOE_AST_UNARY, operator->span);
        if (operator->kind == JOE_TOK_AMP) {
            parser->ast->nodes[unary - 1].mutable_binding =
                match(parser, JOE_TOK_MUT);
        }
        parser->ast->nodes[unary - 1].token_kind = operator->kind;
        child(parser, unary, parse_expression(parser, 8));
        left = unary;
    } else {
        left = parse_postfix(parser);
    }
    while (true) {
        JoeTokenKind kind = peek(parser)->kind;
        int current_precedence = precedence(kind);
        if (current_precedence < minimum_precedence || current_precedence == 0) {
            break;
        }
        const JoeToken *operator = advance(parser);
        JoeAstId right = parse_expression(parser, current_precedence + 1);
        JoeAstId binary = node(parser, JOE_AST_BINARY,
                               join(parser->ast->nodes[left - 1].span,
                                    parser->ast->nodes[right - 1].span));
        parser->ast->nodes[binary - 1].token_kind = operator->kind;
        child(parser, binary, left);
        child(parser, binary, right);
        left = binary;
    }
    return left;
}

static JoeSpan parse_path(Parser *parser) {
    JoeSpan start = peek(parser)->span;
    expect(parser, JOE_TOK_IDENTIFIER, "expected identifier in path");
    while (match(parser, JOE_TOK_DOT)) {
        expect(parser, JOE_TOK_IDENTIFIER, "expected identifier after '.'");
    }
    return join(start, previous(parser)->span);
}

static JoeAstId parse_block(Parser *parser) {
    const JoeToken *start = peek(parser);
    expect(parser, JOE_TOK_LBRACE, "expected '{' to start block");
    JoeAstId block = node(parser, JOE_AST_BLOCK, start->span);
    while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
        JoeAstId statement;
        if (match(parser, JOE_TOK_LET)) {
            const JoeToken *let_start = previous(parser);
            bool mutable_binding = match(parser, JOE_TOK_MUT);
            const JoeToken *binding = peek(parser);
            expect(parser, JOE_TOK_IDENTIFIER, "expected binding name");
            JoeSpan type_span = joe_span(0, 0);
            if (match(parser, JOE_TOK_COLON)) {
                type_span = parse_type_span(parser);
            }
            expect(parser, JOE_TOK_EQUAL, "expected '=' in let binding");
            statement = node(parser, JOE_AST_LET,
                             join(let_start->span,
                                   parser->tokens->items[parser->current - 1].span));
            parser->ast->nodes[statement - 1].name_span = binding->span;
            parser->ast->nodes[statement - 1].type_span = type_span;
            parser->ast->nodes[statement - 1].mutable_binding = mutable_binding;
            child(parser, statement, parse_expression(parser, 0));
        } else if (match(parser, JOE_TOK_RETURN)) {
            const JoeToken *return_start = previous(parser);
            statement = node(parser, JOE_AST_RETURN, return_start->span);
            if (!check(parser, JOE_TOK_SEMICOLON) &&
                !check(parser, JOE_TOK_RBRACE)) {
                child(parser, statement, parse_expression(parser, 0));
            }
        } else if (match(parser, JOE_TOK_BREAK)) {
            statement = node(parser, JOE_AST_BREAK, previous(parser)->span);
        } else if (match(parser, JOE_TOK_CONTINUE)) {
            statement = node(parser, JOE_AST_CONTINUE, previous(parser)->span);
        } else if (match(parser, JOE_TOK_WHILE)) {
            const JoeToken *while_start = previous(parser);
            statement = node(parser, JOE_AST_WHILE, while_start->span);
            child(parser, statement, parse_expression(parser, 0));
            child(parser, statement, parse_block(parser));
        } else if (match(parser, JOE_TOK_FOR)) {
            const JoeToken *for_start = previous(parser);
            statement = node(parser, JOE_AST_FOR, for_start->span);
            child(parser, statement, parse_pattern(parser));
            expect(parser, JOE_TOK_IN, "expected 'in' in for loop");
            bool previous_suppress = parser->suppress_constructor;
            parser->suppress_constructor = true;
            child(parser, statement, parse_expression(parser, 0));
            parser->suppress_constructor = previous_suppress;
            child(parser, statement, parse_block(parser));
        } else if (match(parser, JOE_TOK_UNSAFE)) {
            const JoeToken *unsafe_start = previous(parser);
            statement = node(parser, JOE_AST_UNSAFE, unsafe_start->span);
            child(parser, statement, parse_block(parser));
        } else {
            statement = node(parser, JOE_AST_EXPR_STMT, peek(parser)->span);
            child(parser, statement, parse_expression(parser, 0));
        }
        (void)match(parser, JOE_TOK_SEMICOLON);
        child(parser, block, statement);
    }
    if (expect(parser, JOE_TOK_RBRACE, "expected '}' after block")) {
        parser->ast->nodes[block - 1].span =
            join(start->span, previous(parser)->span);
    }
    return block;
}

static JoeAstId parse_struct(Parser *parser) {
    const JoeToken *start = previous(parser);
    const JoeToken *name = peek(parser);
    expect(parser, JOE_TOK_IDENTIFIER, "expected struct name");
    parse_type_parameters(parser);
    JoeAstId structure = node(parser, JOE_AST_STRUCT, start->span);
    parser->ast->nodes[structure - 1].name_span = name->span;
    expect(parser, JOE_TOK_LBRACE, "expected '{' after struct name");
    while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
        const JoeToken *field_start = peek(parser);
        expect(parser, JOE_TOK_IDENTIFIER, "expected field name");
        expect(parser, JOE_TOK_COLON, "expected ':' after field name");
        JoeSpan type_span = parse_type_span(parser);
        JoeAstId field = node(parser, JOE_AST_FIELD, field_start->span);
        parser->ast->nodes[field - 1].name_span = field_start->span;
        parser->ast->nodes[field - 1].type_span = type_span;
        child(parser, structure, field);
        if (!match(parser, JOE_TOK_COMMA)) {
            if (!check(parser, JOE_TOK_RBRACE)) {
                error_current(parser, "JOE2003",
                              "expected ',' between struct fields");
                synchronize(parser);
            }
        }
    }
    expect(parser, JOE_TOK_RBRACE, "expected '}' after struct");
    return structure;
}

static JoeAstId parse_enum(Parser *parser) {
    const JoeToken *start = previous(parser);
    expect(parser, JOE_TOK_IDENTIFIER, "expected enum name");
    parse_type_parameters(parser);
    JoeAstId enumeration = node(parser, JOE_AST_ENUM, start->span);
    expect(parser, JOE_TOK_LBRACE, "expected '{' after enum name");
    while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
        const JoeToken *variant_start = peek(parser);
        expect(parser, JOE_TOK_IDENTIFIER, "expected enum variant name");
        JoeAstId variant = node(parser, JOE_AST_VARIANT, variant_start->span);
        if (match(parser, JOE_TOK_LPAREN)) {
            while (!check(parser, JOE_TOK_RPAREN) && !at_end(parser)) {
                parse_type(parser);
                if (!match(parser, JOE_TOK_COMMA)) {
                    break;
                }
            }
            expect(parser, JOE_TOK_RPAREN, "expected ')' after enum variant");
        } else if (match(parser, JOE_TOK_LBRACE)) {
            while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
                const JoeToken *field_start = peek(parser);
                expect(parser, JOE_TOK_IDENTIFIER, "expected variant field");
                expect(parser, JOE_TOK_COLON, "expected ':' after variant field");
                JoeSpan type_span = parse_type_span(parser);
                JoeAstId field = node(parser, JOE_AST_FIELD, field_start->span);
                parser->ast->nodes[field - 1].name_span = field_start->span;
                parser->ast->nodes[field - 1].type_span = type_span;
                child(parser, variant, field);
                if (!match(parser, JOE_TOK_COMMA)) {
                    break;
                }
            }
            expect(parser, JOE_TOK_RBRACE, "expected '}' after variant fields");
        }
        child(parser, enumeration, variant);
        if (!match(parser, JOE_TOK_COMMA) &&
            !check(parser, JOE_TOK_RBRACE)) {
            error_current(parser, "JOE2005",
                          "expected ',' between enum variants");
            synchronize(parser);
        }
    }
    expect(parser, JOE_TOK_RBRACE, "expected '}' after enum");
    return enumeration;
}

static JoeAstId parse_function_signature(Parser *parser, JoeAstKind kind,
                                         bool has_body) {
    const JoeToken *start = previous(parser);
    const JoeToken *name = peek(parser);
    expect(parser, JOE_TOK_IDENTIFIER, "expected function name");
    parse_type_parameters(parser);
    JoeAstId function = node(parser, kind, start->span);
    parser->ast->nodes[function - 1].name_span = name->span;
    parse_parameter_list(parser, function);
    if (match(parser, JOE_TOK_ARROW)) {
        parser->ast->nodes[function - 1].type_span = parse_type_span(parser);
    }
    if (has_body) {
        child(parser, function, parse_block(parser));
    } else {
        expect(parser, JOE_TOK_SEMICOLON,
               "expected ';' after interface method signature");
    }
    return function;
}

static JoeAstId parse_function(Parser *parser) {
    return parse_function_signature(parser, JOE_AST_FN, true);
}

static JoeAstId parse_interface(Parser *parser) {
    const JoeToken *start = previous(parser);
    expect(parser, JOE_TOK_IDENTIFIER, "expected interface name");
    parse_type_parameters(parser);
    JoeAstId interface = node(parser, JOE_AST_INTERFACE, start->span);
    expect(parser, JOE_TOK_LBRACE, "expected '{' after interface name");
    while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
        if (!match(parser, JOE_TOK_FN)) {
            error_current(parser, "JOE2006", "expected interface method");
            synchronize(parser);
            continue;
        }
        child(parser, interface, parse_function_signature(parser, JOE_AST_FN,
                                                          false));
    }
    expect(parser, JOE_TOK_RBRACE, "expected '}' after interface");
    return interface;
}

static JoeAstId parse_impl(Parser *parser) {
    const JoeToken *start = previous(parser);
    parse_type_parameters(parser);
    JoeAstId implementation = node(parser, JOE_AST_IMPL, start->span);
    parse_type(parser);
    if (match(parser, JOE_TOK_FOR)) {
        parse_type(parser);
    }
    expect(parser, JOE_TOK_LBRACE, "expected '{' after impl target");
    while (!check(parser, JOE_TOK_RBRACE) && !at_end(parser)) {
        if (match(parser, JOE_TOK_FN)) {
            child(parser, implementation, parse_function(parser));
        } else {
            error_current(parser, "JOE2007", "expected method in impl block");
            synchronize(parser);
        }
    }
    expect(parser, JOE_TOK_RBRACE, "expected '}' after impl block");
    return implementation;
}

static JoeAstId parse_const(Parser *parser) {
    const JoeToken *start = previous(parser);
    const JoeToken *name = peek(parser);
    expect(parser, JOE_TOK_IDENTIFIER, "expected constant name");
    expect(parser, JOE_TOK_COLON, "expected ':' after constant name");
    JoeSpan type_span = parse_type_span(parser);
    expect(parser, JOE_TOK_EQUAL, "expected '=' in constant declaration");
    JoeAstId constant = node(parser, JOE_AST_CONST, start->span);
    parser->ast->nodes[constant - 1].name_span = name->span;
    parser->ast->nodes[constant - 1].type_span = type_span;
    child(parser, constant, parse_expression(parser, 0));
    (void)match(parser, JOE_TOK_SEMICOLON);
    return constant;
}

static JoeAstId parse_type_alias(Parser *parser) {
    const JoeToken *start = previous(parser);
    const JoeToken *name = peek(parser);
    expect(parser, JOE_TOK_IDENTIFIER, "expected type alias name");
    parse_type_parameters(parser);
    expect(parser, JOE_TOK_EQUAL, "expected '=' in type alias");
    JoeAstId alias = node(parser, JOE_AST_TYPE, start->span);
    parser->ast->nodes[alias - 1].name_span = name->span;
    parser->ast->nodes[alias - 1].type_span = parse_type_span(parser);
    (void)match(parser, JOE_TOK_SEMICOLON);
    return alias;
}

bool joe_parse(const JoeSource *source, const JoeTokenArray *tokens,
               JoeAst *ast, JoeDiagnosticBag *diagnostics) {
    Parser parser = {source, tokens, ast, diagnostics, 0, false};
    ast->root = node(&parser, JOE_AST_SOURCE, joe_span(0, source->length));
    while (!at_end(&parser)) {
        JoeAstId declaration = JOE_AST_NONE;
        if (match(&parser, JOE_TOK_MODULE)) {
            const JoeToken *start = previous(&parser);
            JoeSpan path = parse_path(&parser);
            (void)match(&parser, JOE_TOK_SEMICOLON);
            declaration = node(&parser, JOE_AST_MODULE,
                               join(start->span, previous(&parser)->span));
            parser.ast->nodes[declaration - 1].name_span = path;
        } else if (match(&parser, JOE_TOK_IMPORT)) {
            const JoeToken *start = previous(&parser);
            JoeSpan path = parse_path(&parser);
            if (match(&parser, JOE_TOK_AS)) {
                expect(&parser, JOE_TOK_IDENTIFIER, "expected import alias");
            }
            (void)match(&parser, JOE_TOK_SEMICOLON);
            declaration = node(&parser, JOE_AST_IMPORT,
                               join(start->span, previous(&parser)->span));
            parser.ast->nodes[declaration - 1].name_span = path;
        } else if (match(&parser, JOE_TOK_STRUCT)) {
            declaration = parse_struct(&parser);
        } else if (match(&parser, JOE_TOK_ENUM)) {
            declaration = parse_enum(&parser);
        } else if (match(&parser, JOE_TOK_INTERFACE)) {
            declaration = parse_interface(&parser);
        } else if (match(&parser, JOE_TOK_IMPL)) {
            declaration = parse_impl(&parser);
        } else if (match(&parser, JOE_TOK_CONST)) {
            declaration = parse_const(&parser);
        } else if (match(&parser, JOE_TOK_TYPE)) {
            declaration = parse_type_alias(&parser);
        } else if (match(&parser, JOE_TOK_UNSAFE)) {
            const JoeToken *start = previous(&parser);
            if (match(&parser, JOE_TOK_FN)) {
                declaration = node(&parser, JOE_AST_UNSAFE, start->span);
                child(&parser, declaration, parse_function(&parser));
            } else {
                error_current(&parser, "JOE2011",
                              "expected 'fn' after top-level unsafe");
            }
        } else if (match(&parser, JOE_TOK_FN)) {
            declaration = parse_function(&parser);
        } else {
            error_current(&parser, "JOE2004",
                          "expected a top-level declaration");
            synchronize(&parser);
            if (!at_end(&parser) && !check(&parser, JOE_TOK_MODULE) &&
                !check(&parser, JOE_TOK_IMPORT) &&
                !check(&parser, JOE_TOK_STRUCT) && !check(&parser, JOE_TOK_ENUM) &&
                !check(&parser, JOE_TOK_INTERFACE) && !check(&parser, JOE_TOK_IMPL) &&
                !check(&parser, JOE_TOK_CONST) && !check(&parser, JOE_TOK_TYPE) &&
                !check(&parser, JOE_TOK_FN)) {
                advance(&parser);
            }
        }
        if (declaration != JOE_AST_NONE) {
            child(&parser, ast->root, declaration);
        }
    }
    return diagnostics->count == 0;
}
