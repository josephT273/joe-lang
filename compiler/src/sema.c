#include "joe/sema.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    TYPE_UNKNOWN,
    TYPE_ERROR,
    TYPE_UNIT,
    TYPE_BOOL,
    TYPE_CHAR,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_STRING,
    TYPE_FUNCTION,
    TYPE_NAMED,
    TYPE_REFERENCE
} TypeKind;

typedef struct {
    TypeKind kind;
    unsigned bits;
    bool signedness;
    JoeSpan name;
} Type;

typedef struct {
    JoeSpan name;
    Type type;
    JoeAstId declaration;
    unsigned depth;
    bool mutable_binding;
    bool moved;
    unsigned shared_borrows;
    bool mutable_borrowed;
} Symbol;

#define MAX_SYMBOLS 512

typedef struct {
    const JoeSource *source;
    const JoeAst *ast;
    JoeDiagnosticBag *diagnostics;
    Symbol symbols[MAX_SYMBOLS];
    size_t symbol_count;
    unsigned depth;
    Type current_return;
} Checker;

static Type type_unknown(void) {
    return (Type){TYPE_UNKNOWN, 0, false, joe_span(0, 0)};
}

static Type type_error(void) {
    return (Type){TYPE_ERROR, 0, false, joe_span(0, 0)};
}

static Type type_int(unsigned bits, bool signedness) {
    return (Type){TYPE_INT, bits, signedness, joe_span(0, 0)};
}

static Type type_reference(bool mutable_reference) {
    return (Type){TYPE_REFERENCE, 0, mutable_reference, joe_span(0, 0)};
}

static bool span_valid(JoeSpan span) {
    return span.end > span.start;
}

static bool source_text_is(const Checker *checker, JoeSpan span,
                           const char *text) {
    size_t length = strlen(text);
    return span.end >= span.start && span.end - span.start == length &&
        span.end <= checker->source->length &&
        memcmp(checker->source->text + span.start, text, length) == 0;
}

static bool source_text_starts_with(const Checker *checker, JoeSpan span,
                                    const char *text) {
    size_t length = strlen(text);
    return span.end >= span.start && span.end - span.start >= length &&
        span.end <= checker->source->length &&
        memcmp(checker->source->text + span.start, text, length) == 0;
}

static bool is_builtin_name(const Checker *checker, JoeSpan span,
                            const char *name) {
    return source_text_is(checker, span, name);
}

static void error_at(Checker *checker, JoeSpan span, const char *code,
                     const char *message) {
    joe_diagnostics_add(checker->diagnostics, JOE_DIAG_ERROR, code, span,
                        message);
}

static Type type_from_span(const Checker *checker, JoeSpan span) {
    if (!span_valid(span)) {
        return type_unknown();
    }
    if (source_text_is(checker, span, "bool")) {
        return (Type){TYPE_BOOL, 1, false, joe_span(0, 0)};
    }
    if (source_text_is(checker, span, "char")) {
        return (Type){TYPE_CHAR, 32, false, joe_span(0, 0)};
    }
    if (source_text_is(checker, span, "String") ||
        source_text_is(checker, span, "str")) {
        return (Type){TYPE_STRING, 0, false, joe_span(0, 0)};
    }
    if (source_text_is(checker, span, "f32")) {
        return (Type){TYPE_FLOAT, 32, true, joe_span(0, 0)};
    }
    if (source_text_is(checker, span, "f64")) {
        return (Type){TYPE_FLOAT, 64, true, joe_span(0, 0)};
    }
    const char *text = checker->source->text + span.start;
    size_t length = span.end - span.start;
    if ((length == 2 || length == 3 || length == 4) &&
        (text[0] == 'i' || text[0] == 'u')) {
        unsigned bits = 0;
        for (size_t i = 1; i < length; ++i) {
            if (text[i] < '0' || text[i] > '9') {
                return type_unknown();
            }
            bits = bits * 10u + (unsigned)(text[i] - '0');
        }
        if (bits == 8 || bits == 16 || bits == 32 ||
            bits == 64 || bits == 128) {
            return type_int(bits, text[0] == 'i');
        }
    }
    return (Type){TYPE_NAMED, 0, false, span};
}

static bool type_equal(const Checker *checker, Type left, Type right) {
    if (left.kind == TYPE_UNKNOWN || right.kind == TYPE_UNKNOWN ||
        left.kind == TYPE_ERROR || right.kind == TYPE_ERROR) {
        return true;
    }
    if (left.kind == TYPE_NAMED && right.kind == TYPE_NAMED) {
        size_t left_length = left.name.end - left.name.start;
        return left_length == right.name.end - right.name.start &&
            memcmp(checker->source->text + left.name.start,
                   checker->source->text + right.name.start, left_length) == 0;
    }
    if (left.kind == TYPE_REFERENCE && right.kind == TYPE_REFERENCE) {
        return left.signedness == right.signedness;
    }
    return left.kind == right.kind && left.bits == right.bits &&
        left.signedness == right.signedness;
}

static bool is_numeric(Type type) {
    return type.kind == TYPE_INT || type.kind == TYPE_FLOAT;
}

static bool is_copy_type(Type type) {
    return type.kind == TYPE_BOOL || type.kind == TYPE_CHAR ||
        type.kind == TYPE_INT || type.kind == TYPE_FLOAT ||
        type.kind == TYPE_FUNCTION || type.kind == TYPE_REFERENCE;
}

static Type record_type(Checker *checker, JoeAstId id, Type type) {
    checker->ast->nodes[id - 1].inferred_type = (JoeTypeKind)type.kind;
    return type;
}

static void check_integer_literal(Checker *checker, JoeAstId id) {
    const JoeAstNode *node = &checker->ast->nodes[id - 1];
    size_t length = node->span.end - node->span.start;
    if (length >= 128) {
        error_at(checker, node->span, "JOE3026",
                 "integer literal is too large for the default integer type");
        return;
    }
    char buffer[128];
    size_t written = 0;
    for (size_t i = node->span.start; i < node->span.end; ++i) {
        if (checker->source->text[i] != '_') {
            buffer[written++] = checker->source->text[i];
        }
    }
    buffer[written] = '\0';
    int base = 0;
    char *end = NULL;
    errno = 0;
    unsigned long long value = strtoull(buffer, &end, base);
    if (errno == ERANGE || end == buffer || value > 2147483647ULL) {
        error_at(checker, node->span, "JOE3026",
                 "integer literal is outside the default i32 range");
    }
}

static bool name_equal(const Checker *checker, JoeSpan left, JoeSpan right) {
    size_t left_length = left.end - left.start;
    return left_length == right.end - right.start &&
        left.end <= checker->source->length && right.end <= checker->source->length &&
        memcmp(checker->source->text + left.start,
               checker->source->text + right.start, left_length) == 0;
}

static Symbol *lookup(Checker *checker, JoeSpan name) {
    for (size_t i = checker->symbol_count; i > 0; --i) {
        Symbol *symbol = &checker->symbols[i - 1];
        if (symbol->depth <= checker->depth &&
            name_equal(checker, symbol->name, name)) {
            return symbol;
        }
    }
    return NULL;
}

static Type resolve_type(Checker *checker, Type type, JoeSpan span) {
    if (type.kind != TYPE_NAMED) {
        return type;
    }
    Symbol *symbol = lookup(checker, type.name);
    if (symbol == NULL ||
        (checker->ast->nodes[symbol->declaration - 1].kind != JOE_AST_STRUCT &&
         checker->ast->nodes[symbol->declaration - 1].kind != JOE_AST_ENUM &&
         checker->ast->nodes[symbol->declaration - 1].kind != JOE_AST_TYPE)) {
        error_at(checker, span, "JOE3022", "unknown type name");
        return type_error();
    }
    return type;
}

static void declare(Checker *checker, JoeSpan name, Type type,
                    JoeAstId declaration, bool mutable_binding) {
    if (!span_valid(name)) {
        return;
    }
    for (size_t i = checker->symbol_count; i > 0; --i) {
        Symbol *existing = &checker->symbols[i - 1];
        if (existing->depth < checker->depth) {
            break;
        }
        if (existing->depth == checker->depth &&
            name_equal(checker, existing->name, name)) {
            error_at(checker, name, "JOE3001", "duplicate declaration");
            return;
        }
    }
    if (checker->symbol_count == MAX_SYMBOLS) {
        error_at(checker, name, "JOE3000", "too many declarations in scope");
        return;
    }
    checker->symbols[checker->symbol_count++] =
        (Symbol){name, type, declaration, checker->depth, mutable_binding, false,
                 0, false};
}

static void enter_scope(Checker *checker) {
    ++checker->depth;
}

static void leave_scope(Checker *checker) {
    if (checker->depth > 0) {
        --checker->depth;
    }
}

static Type check_expression(Checker *checker, JoeAstId id);
static void check_statement(Checker *checker, JoeAstId id);

static Type literal_type(JoeTokenKind token) {
    switch (token) {
    case JOE_TOK_TRUE:
    case JOE_TOK_FALSE: return (Type){TYPE_BOOL, 1, false, joe_span(0, 0)};
    case JOE_TOK_CHAR: return (Type){TYPE_CHAR, 32, false, joe_span(0, 0)};
    case JOE_TOK_STRING: return (Type){TYPE_STRING, 0, false, joe_span(0, 0)};
    case JOE_TOK_FLOAT: return (Type){TYPE_FLOAT, 64, true, joe_span(0, 0)};
    case JOE_TOK_INTEGER: return type_int(32, true);
    default: return type_unknown();
    }
}

static JoeAstId first_child(const Checker *checker, JoeAstId id) {
    return checker->ast->nodes[id - 1].first_child;
}

static JoeAstId next_child(const Checker *checker, JoeAstId id) {
    return checker->ast->nodes[id - 1].next_sibling;
}

static Type check_call(Checker *checker, JoeAstId id) {
    JoeAstId callee = first_child(checker, id);
    Type callee_type = check_expression(checker, callee);
    bool builtin_println = callee != JOE_AST_NONE &&
        is_builtin_name(checker, checker->ast->nodes[callee - 1].span,
                        "println");
    bool builtin_print = callee != JOE_AST_NONE &&
        is_builtin_name(checker, checker->ast->nodes[callee - 1].span,
                        "print");
    Symbol *function = NULL;
    if (callee != JOE_AST_NONE &&
        checker->ast->nodes[callee - 1].kind == JOE_AST_NAME) {
        function = lookup(checker, checker->ast->nodes[callee - 1].span);
    }
    unsigned argument_count = 0;
    JoeAstId parameter = JOE_AST_NONE;
    if (function != NULL) {
        parameter = first_child(checker, function->declaration);
        while (parameter != JOE_AST_NONE &&
               checker->ast->nodes[parameter - 1].kind != JOE_AST_PARAM) {
            parameter = next_child(checker, parameter);
        }
    }
    for (JoeAstId argument = next_child(checker, callee);
         argument != JOE_AST_NONE; argument = next_child(checker, argument)) {
        Type argument_type = check_expression(checker, argument);
        if (parameter != JOE_AST_NONE) {
            Type parameter_type = resolve_type(
                checker,
                type_from_span(checker,
                               checker->ast->nodes[parameter - 1].type_span),
                checker->ast->nodes[parameter - 1].type_span);
            if (!type_equal(checker, parameter_type, argument_type)) {
                error_at(checker, checker->ast->nodes[argument - 1].span,
                         "JOE3017",
                         "argument type does not match parameter type");
            }
            parameter = next_child(checker, parameter);
            while (parameter != JOE_AST_NONE &&
                   checker->ast->nodes[parameter - 1].kind != JOE_AST_PARAM) {
                parameter = next_child(checker, parameter);
            }
        }
        ++argument_count;
    }
    if (builtin_println || builtin_print) {
        if (argument_count != 1) {
            error_at(checker, checker->ast->nodes[id - 1].span, "JOE3004",
                     "print functions require exactly one argument");
        }
        JoeAstId argument = next_child(checker, callee);
        if (argument != JOE_AST_NONE &&
            literal_type(checker->ast->nodes[argument - 1].token_kind).kind !=
                TYPE_STRING) {
            error_at(checker, checker->ast->nodes[argument - 1].span, "JOE3017",
                     "print functions currently require a String literal");
        }
        return (Type){TYPE_UNIT, 0, false, joe_span(0, 0)};
    }
    if (function != NULL && function->type.kind == TYPE_FUNCTION &&
        (checker->ast->nodes[function->declaration - 1].kind == JOE_AST_FN ||
         checker->ast->nodes[function->declaration - 1].kind == JOE_AST_UNSAFE)) {
        unsigned parameter_count = 0;
        for (JoeAstId child = first_child(checker, function->declaration);
             child != JOE_AST_NONE; child = next_child(checker, child)) {
            if (checker->ast->nodes[child - 1].kind == JOE_AST_PARAM) {
                ++parameter_count;
            }
        }
        if (parameter_count != argument_count) {
            error_at(checker, checker->ast->nodes[id - 1].span, "JOE3004",
                     "function argument count does not match its parameters");
        }
        return type_from_span(checker,
                              checker->ast->nodes[function->declaration - 1]
                                  .type_span);
    }
    if (callee_type.kind != TYPE_UNKNOWN && callee_type.kind != TYPE_FUNCTION) {
        error_at(checker, checker->ast->nodes[callee - 1].span, "JOE3005",
                 "expression is not callable");
    }
    return type_unknown();
}

static Type check_expression(Checker *checker, JoeAstId id) {
    if (id == JOE_AST_NONE) {
        return record_type(checker, id, type_unknown());
    }
    const JoeAstNode *node = &checker->ast->nodes[id - 1];
    switch (node->kind) {
    case JOE_AST_NAME: {
        if (is_builtin_name(checker, node->span, "println") ||
            is_builtin_name(checker, node->span, "print")) {
            return record_type(checker, id,
                               (Type){TYPE_FUNCTION, 0, false, joe_span(0, 0)});
        }
        Symbol *symbol = lookup(checker, node->span);
        if (symbol == NULL) {
            error_at(checker, node->span, "JOE3002", "unresolved name");
            return type_error();
        }
        if (symbol->moved) {
            error_at(checker, node->span, "JOE5001",
                     "use of moved value");
            return type_error();
        }
        return record_type(checker, id, symbol->type);
    }
    case JOE_AST_LITERAL:
        if (node->token_kind == JOE_TOK_INTEGER) {
            check_integer_literal(checker, id);
        }
        return record_type(checker, id, literal_type(node->token_kind));
    case JOE_AST_CALL:
        return record_type(checker, id, check_call(checker, id));
    case JOE_AST_FIELD_ACCESS:
        (void)check_expression(checker, first_child(checker, id));
        return record_type(checker, id, type_unknown());
    case JOE_AST_INDEX: {
        JoeAstId base = first_child(checker, id);
        JoeAstId index = next_child(checker, base);
        Type base_type = check_expression(checker, base);
        Type index_type = check_expression(checker, index);
        if (index_type.kind != TYPE_UNKNOWN && index_type.kind != TYPE_INT) {
            error_at(checker, checker->ast->nodes[index - 1].span, "JOE3006",
                     "index expression must be an integer");
        }
        return record_type(checker, id, base_type);
    }
    case JOE_AST_UNARY: {
        JoeAstId operand_id = first_child(checker, id);
        Type operand = check_expression(checker, operand_id);
        if (node->token_kind == JOE_TOK_AMP &&
            operand_id != JOE_AST_NONE &&
            checker->ast->nodes[operand_id - 1].kind == JOE_AST_NAME) {
            Symbol *source = lookup(checker,
                                    checker->ast->nodes[operand_id - 1].span);
            bool mutable_reference = node->mutable_binding;
            if (source != NULL) {
                if (mutable_reference && !source->mutable_binding) {
                    error_at(checker, node->span, "JOE5002",
                             "mutable borrow requires a mutable binding");
                } else if (mutable_reference &&
                           (source->mutable_borrowed ||
                            source->shared_borrows != 0)) {
                    error_at(checker, node->span, "JOE5003",
                             "cannot mutably borrow an already borrowed value");
                } else if (!mutable_reference && source->mutable_borrowed) {
                    error_at(checker, node->span, "JOE5004",
                             "cannot shared-borrow a mutably borrowed value");
                } else if (mutable_reference) {
                    source->mutable_borrowed = true;
                } else {
                    ++source->shared_borrows;
                }
            }
            return record_type(checker, id, type_reference(mutable_reference));
        }
        if (node->token_kind == JOE_TOK_BANG &&
            operand.kind != TYPE_BOOL && operand.kind != TYPE_UNKNOWN) {
            error_at(checker, node->span, "JOE3007",
                     "logical negation requires bool");
        } else if ((node->token_kind == JOE_TOK_MINUS ||
                    node->token_kind == JOE_TOK_STAR) &&
                   !is_numeric(operand) && operand.kind != TYPE_UNKNOWN) {
            error_at(checker, node->span, "JOE3008",
                     "unary numeric operator requires a numeric value");
        }
        return record_type(checker, id, node->token_kind == JOE_TOK_BANG ?
            (Type){TYPE_BOOL, 1, false, joe_span(0, 0)} : operand);
    }
    case JOE_AST_BINARY: {
        JoeAstId left_id = first_child(checker, id);
        Type left = check_expression(checker, left_id);
        Type right = check_expression(checker, next_child(checker, left_id));
        JoeTokenKind operator = node->token_kind;
        if (operator == JOE_TOK_AND_AND || operator == JOE_TOK_OR_OR) {
            if ((left.kind != TYPE_BOOL && left.kind != TYPE_UNKNOWN) ||
                (right.kind != TYPE_BOOL && right.kind != TYPE_UNKNOWN)) {
                error_at(checker, node->span, "JOE3009",
                         "logical operators require bool operands");
            }
            return record_type(checker, id,
                               (Type){TYPE_BOOL, 1, false, joe_span(0, 0)});
        }
        if (operator == JOE_TOK_EQUAL) {
            if (checker->ast->nodes[left_id - 1].kind == JOE_AST_NAME) {
                Symbol *target = lookup(checker,
                                        checker->ast->nodes[left_id - 1].span);
                if (target != NULL && !target->mutable_binding) {
                    error_at(checker, checker->ast->nodes[left_id - 1].span,
                             "JOE3030", "cannot assign to an immutable binding");
                }
                if (target != NULL &&
                    (target->mutable_borrowed || target->shared_borrows != 0)) {
                    error_at(checker, checker->ast->nodes[left_id - 1].span,
                             "JOE5005",
                             "cannot mutate a borrowed value");
                }
            }
            if (!type_equal(checker, left, right)) {
                error_at(checker, node->span, "JOE3018",
                         "assigned value has a different type");
            }
            return left;
        }
        if (operator == JOE_TOK_EQUAL_EQUAL || operator == JOE_TOK_BANG_EQUAL ||
            operator == JOE_TOK_LESS || operator == JOE_TOK_LESS_EQUAL ||
            operator == JOE_TOK_GREATER || operator == JOE_TOK_GREATER_EQUAL) {
            if (!type_equal(checker, left, right)) {
                error_at(checker, node->span, "JOE3010",
                         "comparison operands have different types");
            }
            return record_type(checker, id,
                               (Type){TYPE_BOOL, 1, false, joe_span(0, 0)});
        }
        if (!type_equal(checker, left, right) ||
            (!is_numeric(left) && left.kind != TYPE_UNKNOWN)) {
            error_at(checker, node->span, "JOE3011",
                     "arithmetic operands must have the same numeric type");
        }
        return record_type(checker, id, left);
    }
    case JOE_AST_CONSTRUCTOR: {
        JoeAstId type_name = first_child(checker, id);
        Symbol *type_symbol = type_name == JOE_AST_NONE ? NULL :
            lookup(checker, checker->ast->nodes[type_name - 1].span);
        if (type_symbol == NULL ||
            checker->ast->nodes[type_symbol->declaration - 1].kind !=
                JOE_AST_STRUCT) {
            error_at(checker, node->span, "JOE3023",
                     "constructor target is not a known struct");
            return record_type(checker, id, type_error());
        }
        JoeAstId field = next_child(checker, type_name);
        while (field != JOE_AST_NONE) {
            const JoeAstNode *initializer = &checker->ast->nodes[field - 1];
            JoeAstId value = first_child(checker, field);
            JoeAstId declared_field = first_child(checker,
                                                  type_symbol->declaration);
            while (declared_field != JOE_AST_NONE &&
                   !name_equal(checker, initializer->name_span,
                               checker->ast->nodes[declared_field - 1].name_span)) {
                declared_field = next_child(checker, declared_field);
            }
            if (declared_field == JOE_AST_NONE) {
                error_at(checker, initializer->name_span, "JOE3024",
                         "unknown struct field");
            } else {
                Type expected = resolve_type(
                    checker,
                    type_from_span(checker,
                                   checker->ast->nodes[declared_field - 1]
                                       .type_span),
                    checker->ast->nodes[declared_field - 1].type_span);
                Type actual = check_expression(checker, value);
                if (!type_equal(checker, expected, actual)) {
                    error_at(checker, initializer->span, "JOE3025",
                             "struct field value has the wrong type");
                }
            }
            field = next_child(checker, field);
        }
        return record_type(checker, id, type_symbol->type);
    }
    case JOE_AST_CLOSURE:
        return record_type(checker, id,
                           (Type){TYPE_FUNCTION, 0, false, joe_span(0, 0)});
    case JOE_AST_BLOCK:
        enter_scope(checker);
        for (JoeAstId child = first_child(checker, id); child != JOE_AST_NONE;
             child = next_child(checker, child)) {
            check_statement(checker, child);
        }
        leave_scope(checker);
        return record_type(checker, id, type_unknown());
    case JOE_AST_IF: {
        JoeAstId condition = first_child(checker, id);
        Type condition_type = check_expression(checker, condition);
        if (condition_type.kind != TYPE_BOOL &&
            condition_type.kind != TYPE_UNKNOWN) {
            error_at(checker, checker->ast->nodes[condition - 1].span, "JOE3012",
                     "if condition must be bool");
        }
        for (JoeAstId child = next_child(checker, condition);
             child != JOE_AST_NONE; child = next_child(checker, child)) {
            (void)check_expression(checker, child);
        }
        return record_type(checker, id, type_unknown());
    }
    case JOE_AST_MATCH: {
        JoeAstId scrutinee = first_child(checker, id);
        (void)check_expression(checker, scrutinee);
        for (JoeAstId arm = next_child(checker, scrutinee);
             arm != JOE_AST_NONE; arm = next_child(checker, arm)) {
            JoeAstId arm_child = next_child(checker, first_child(checker, arm));
            if (arm_child != JOE_AST_NONE) {
                if (checker->ast->nodes[arm_child - 1].kind ==
                    JOE_AST_MATCH_GUARD) {
                    Type guard = check_expression(checker,
                                                  first_child(checker, arm_child));
                    if (guard.kind != TYPE_BOOL &&
                        guard.kind != TYPE_UNKNOWN) {
                        error_at(checker, checker->ast->nodes[arm_child - 1].span,
                                 "JOE3013", "match guard must be bool");
                    }
                    arm_child = next_child(checker, arm_child);
                }
                (void)check_expression(checker, arm_child);
            }
        }
        return record_type(checker, id, type_unknown());
    }
    default:
        return record_type(checker, id, type_unknown());
    }
}

static void check_statement(Checker *checker, JoeAstId id) {
    const JoeAstNode *node = &checker->ast->nodes[id - 1];
    switch (node->kind) {
    case JOE_AST_LET: {
        JoeAstId initializer = first_child(checker, id);
        Type actual = check_expression(checker, initializer);
        Type declared = resolve_type(checker, type_from_span(checker,
                                                             node->type_span),
                                     node->type_span);
        if (span_valid(node->type_span) &&
            !type_equal(checker, declared, actual)) {
            error_at(checker, node->type_span, "JOE3014",
                     "initializer type does not match binding type");
        }
        JoeAstId initializer_node = initializer;
        if (initializer_node != JOE_AST_NONE &&
            checker->ast->nodes[initializer_node - 1].kind == JOE_AST_NAME) {
            Symbol *source = lookup(checker,
                                    checker->ast->nodes[initializer_node - 1]
                                        .span);
            if (source != NULL && !is_copy_type(source->type)) {
                source->moved = true;
            }
        }
        declare(checker, node->name_span,
                span_valid(node->type_span) ? declared : actual, id,
                node->mutable_binding);
        break;
    }
    case JOE_AST_RETURN: {
        Type actual = type_unknown();
        if (first_child(checker, id) != JOE_AST_NONE) {
            actual = check_expression(checker, first_child(checker, id));
        }
        if (!type_equal(checker, checker->current_return, actual)) {
            error_at(checker, node->span, "JOE3015",
                     "return expression does not match function return type");
        }
        break;
    }
    case JOE_AST_WHILE: {
        JoeAstId condition = first_child(checker, id);
        Type type = check_expression(checker, condition);
        if (type.kind != TYPE_BOOL && type.kind != TYPE_UNKNOWN) {
            error_at(checker, checker->ast->nodes[condition - 1].span, "JOE3016",
                     "while condition must be bool");
        }
        check_expression(checker, next_child(checker, condition));
        break;
    }
    case JOE_AST_FOR:
        (void)check_expression(checker, next_child(checker,
                                  first_child(checker, id)));
        check_expression(checker, next_child(checker,
                            next_child(checker, first_child(checker, id))));
        break;
    case JOE_AST_EXPR_STMT:
        (void)check_expression(checker, first_child(checker, id));
        break;
    case JOE_AST_UNSAFE:
        if (first_child(checker, id) != JOE_AST_NONE) {
            check_expression(checker, first_child(checker, id));
        }
        break;
    case JOE_AST_BLOCK:
        enter_scope(checker);
        for (JoeAstId child = first_child(checker, id); child != JOE_AST_NONE;
             child = next_child(checker, child)) {
            check_statement(checker, child);
        }
        leave_scope(checker);
        break;
    default:
        (void)check_expression(checker, id);
        break;
    }
}

static void check_function(Checker *checker, JoeAstId function) {
    const JoeAstNode *node = &checker->ast->nodes[function - 1];
    checker->current_return = span_valid(node->type_span) ?
        resolve_type(checker, type_from_span(checker, node->type_span),
                     node->type_span) :
        (Type){TYPE_UNIT, 0, false, joe_span(0, 0)};
    enter_scope(checker);
    for (JoeAstId child = first_child(checker, function);
         child != JOE_AST_NONE; child = next_child(checker, child)) {
        const JoeAstNode *child_node = &checker->ast->nodes[child - 1];
        if (child_node->kind == JOE_AST_PARAM) {
            declare(checker, child_node->name_span,
                                 resolve_type(checker,
                                 type_from_span(checker, child_node->type_span),
                                 child_node->type_span), child, false);
        } else if (child_node->kind == JOE_AST_BLOCK) {
            check_statement(checker, child);
        }
    }
    leave_scope(checker);
}

bool joe_check(const JoeSource *source, const JoeAst *ast,
               JoeDiagnosticBag *diagnostics) {
    Checker checker = {0};
    checker.source = source;
    checker.ast = ast;
    checker.diagnostics = diagnostics;
    checker.current_return = type_unknown();
    JoeAstId root = ast->root;
    size_t module_count = 0;
    for (JoeAstId child = first_child(&checker, root); child != JOE_AST_NONE;
         child = next_child(&checker, child)) {
        if (ast->nodes[child - 1].kind == JOE_AST_MODULE) {
            ++module_count;
        }
    }
    if (module_count == 0) {
        error_at(&checker, joe_span(0, 0), "JOE3020",
                 "source file must declare a module");
    } else if (module_count > 1) {
        error_at(&checker, ast->nodes[root - 1].span, "JOE3021",
                 "source file must declare only one module");
    }
    for (JoeAstId import = first_child(&checker, root);
         import != JOE_AST_NONE; import = next_child(&checker, import)) {
        if (ast->nodes[import - 1].kind != JOE_AST_IMPORT) {
            continue;
        }
        if (!source_text_starts_with(&checker, ast->nodes[import - 1].name_span,
                                     "std.")) {
            error_at(&checker, ast->nodes[import - 1].name_span, "JOE3027",
                     "import cannot be resolved in single-file mode; only std.* imports are available");
        }
        for (JoeAstId other = first_child(&checker, root);
             other != import; other = next_child(&checker, other)) {
            if (ast->nodes[other - 1].kind == JOE_AST_IMPORT &&
                name_equal(&checker, ast->nodes[other - 1].name_span,
                           ast->nodes[import - 1].name_span)) {
                error_at(&checker, ast->nodes[import - 1].name_span, "JOE3028",
                         "duplicate import");
                break;
            }
        }
    }
    for (JoeAstId child = first_child(&checker, root); child != JOE_AST_NONE;
         child = next_child(&checker, child)) {
        JoeAstNode *node = &ast->nodes[child - 1];
        if (node->kind == JOE_AST_STRUCT || node->kind == JOE_AST_ENUM ||
            node->kind == JOE_AST_TYPE) {
            declare(&checker, node->name_span,
                    (Type){TYPE_NAMED, 0, false, node->name_span}, child,
                    false);
        } else if (node->kind == JOE_AST_FN) {
            declare(&checker, node->name_span,
                    (Type){TYPE_FUNCTION, 0, false, joe_span(0, 0)}, child,
                    false);
        } else if (node->kind == JOE_AST_CONST) {
            declare(&checker, node->name_span,
                    type_from_span(&checker, node->type_span), child, false);
        } else if (node->kind == JOE_AST_UNSAFE &&
                   first_child(&checker, child) != JOE_AST_NONE) {
            JoeAstId function = first_child(&checker, child);
            declare(&checker, ast->nodes[function - 1].name_span,
                    (Type){TYPE_FUNCTION, 0, false, joe_span(0, 0)}, function,
                    false);
        }
    }
    for (JoeAstId child = first_child(&checker, root); child != JOE_AST_NONE;
         child = next_child(&checker, child)) {
        JoeAstKind kind = ast->nodes[child - 1].kind;
        if (kind == JOE_AST_FN) {
            check_function(&checker, child);
        } else if (kind == JOE_AST_UNSAFE &&
                   first_child(&checker, child) != JOE_AST_NONE) {
            check_function(&checker, first_child(&checker, child));
        } else if (kind == JOE_AST_CONST) {
            JoeAstId initializer = first_child(&checker, child);
            Type actual = check_expression(&checker, initializer);
            Type declared = resolve_type(
                &checker,
                type_from_span(&checker, ast->nodes[child - 1].type_span),
                ast->nodes[child - 1].type_span);
            if (!type_equal(&checker, declared, actual)) {
                error_at(&checker, ast->nodes[child - 1].span, "JOE3014",
                         "initializer type does not match constant type");
            }
        } else if (kind == JOE_AST_STRUCT) {
            for (JoeAstId field = first_child(&checker, child);
                 field != JOE_AST_NONE; field = next_child(&checker, field)) {
                resolve_type(&checker,
                             type_from_span(&checker,
                                            ast->nodes[field - 1].type_span),
                             ast->nodes[field - 1].type_span);
            }
        }
    }
    return diagnostics->count == 0;
}
