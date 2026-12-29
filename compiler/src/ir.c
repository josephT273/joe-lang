#include "joe/ir.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    JoeSpan name;
    JoeIrValue value;
} Local;

typedef struct {
    const JoeSource *source;
    JoeIrFunction *function;
    JoeDiagnosticBag *diagnostics;
    Local locals[64];
    size_t local_count;
    unsigned loop_depth;
} Lowerer;

static JoeAstId first_child(const JoeAst *ast, JoeAstId id) {
    return ast->nodes[id - 1].first_child;
}

static JoeAstId next_child(const JoeAst *ast, JoeAstId id) {
    return ast->nodes[id - 1].next_sibling;
}

static bool copy_span_text(const JoeSource *source, JoeSpan span, char *out,
                           size_t capacity) {
    if (span.end <= span.start || span.end > source->length ||
        span.end - span.start >= capacity) {
        return false;
    }
    size_t length = span.end - span.start;
    memcpy(out, source->text + span.start, length);
    out[length] = '\0';
    return true;
}

static bool same_name(const JoeSource *source, JoeSpan left, JoeSpan right) {
    return left.end - left.start == right.end - right.start &&
        left.end <= source->length && right.end <= source->length &&
        memcmp(source->text + left.start, source->text + right.start,
               left.end - left.start) == 0;
}

static void ir_error(Lowerer *lowerer, JoeSpan span, const char *code,
                     const char *message) {
    joe_diagnostics_add(lowerer->diagnostics, JOE_DIAG_ERROR, code, span,
                        message);
}

static JoeIrValue next_value(Lowerer *lowerer) {
    if (lowerer->function->next_value == JOE_IR_NONE) {
        lowerer->function->next_value = 1;
    }
    return lowerer->function->next_value++;
}

static JoeIrInstruction *add_instruction(Lowerer *lowerer, JoeIrOpcode opcode) {
    if (lowerer->function->instruction_count == JOE_IR_MAX_INSTRUCTIONS) {
        ir_error(lowerer, joe_span(0, 0), "JOE4000",
                 "IR function has too many instructions");
        return NULL;
    }
    JoeIrInstruction *instruction =
        &lowerer->function->instructions[lowerer->function->instruction_count++];
    *instruction = (JoeIrInstruction){0};
    instruction->opcode = opcode;
    return instruction;
}

static JoeIrValue lookup_local(const Lowerer *lowerer, JoeSpan name) {
    for (size_t i = lowerer->local_count; i > 0; --i) {
        if (same_name(lowerer->source, lowerer->locals[i - 1].name, name)) {
            return lowerer->locals[i - 1].value;
        }
    }
    return JOE_IR_NONE;
}

static bool add_local(Lowerer *lowerer, JoeSpan name, JoeIrValue value) {
    if (lowerer->local_count == sizeof(lowerer->locals) /
                                    sizeof(lowerer->locals[0])) {
        return false;
    }
    lowerer->locals[lowerer->local_count++] = (Local){name, value};
    return true;
}

static JoeIrValue lower_expression(Lowerer *lowerer, const JoeAst *ast,
                                   JoeAstId id);

static JoeIrValue lower_call(Lowerer *lowerer, const JoeAst *ast, JoeAstId id) {
    JoeAstId callee = first_child(ast, id);
    if (callee == JOE_AST_NONE ||
        ast->nodes[callee - 1].kind != JOE_AST_NAME ||
        ast->nodes[callee - 1].span.end <= ast->nodes[callee - 1].span.start) {
        ir_error(lowerer, ast->nodes[id - 1].span, "JOE4001",
                 "C backend supports calls to named functions only");
        return JOE_IR_NONE;
    }
    char callee_name[64];
    if (!copy_span_text(lowerer->source, ast->nodes[callee - 1].span,
                        callee_name, sizeof(callee_name))) {
        return JOE_IR_NONE;
    }
    if (strcmp(callee_name, "println") == 0 ||
        strcmp(callee_name, "print") == 0) {
        JoeAstId argument = next_child(ast, callee);
        if (argument == JOE_AST_NONE ||
            ast->nodes[argument - 1].token_kind != JOE_TOK_STRING ||
            next_child(ast, argument) != JOE_AST_NONE) {
            ir_error(lowerer, ast->nodes[id - 1].span, "JOE4007",
                     "print functions require one string literal in the native backend");
            return JOE_IR_NONE;
        }
        JoeIrInstruction *instruction = add_instruction(
            lowerer, JOE_IR_PRINTLN_STRING);
        if (instruction == NULL ||
            !copy_span_text(lowerer->source, ast->nodes[argument - 1].span,
                            instruction->name, sizeof(instruction->name))) {
            return JOE_IR_NONE;
        }
        instruction->immediate = strcmp(callee_name, "println") == 0;
        return JOE_IR_NONE;
    }
    JoeIrValue args[JOE_IR_MAX_ARGS];
    size_t argument_count = 0;
    for (JoeAstId argument = next_child(ast, callee);
         argument != JOE_AST_NONE; argument = next_child(ast, argument)) {
        if (argument_count == JOE_IR_MAX_ARGS) {
            ir_error(lowerer, ast->nodes[id - 1].span, "JOE4002",
                     "too many call arguments for IR");
            return JOE_IR_NONE;
        }
        args[argument_count++] = lower_expression(lowerer, ast, argument);
    }
    JoeIrInstruction *instruction = add_instruction(lowerer, JOE_IR_CALL);
    if (instruction == NULL ||
        !copy_span_text(lowerer->source, ast->nodes[callee - 1].span,
                        instruction->name, sizeof(instruction->name))) {
        return JOE_IR_NONE;
    }
    instruction->argument_count = argument_count;
    for (size_t i = 0; i < argument_count; ++i) {
        instruction->args[i] = args[i];
    }
    instruction->result = next_value(lowerer);
    return instruction->result;
}

static JoeIrValue lower_expression(Lowerer *lowerer, const JoeAst *ast,
                                   JoeAstId id) {
    if (id == JOE_AST_NONE) {
        return JOE_IR_NONE;
    }
    const JoeAstNode *node = &ast->nodes[id - 1];
    if (node->kind == JOE_AST_LITERAL &&
        (node->token_kind == JOE_TOK_INTEGER ||
         node->token_kind == JOE_TOK_TRUE ||
         node->token_kind == JOE_TOK_FALSE)) {
        if (node->token_kind == JOE_TOK_TRUE ||
            node->token_kind == JOE_TOK_FALSE) {
            JoeIrInstruction *instruction =
                add_instruction(lowerer, JOE_IR_CONST_I32);
            if (instruction == NULL) {
                return JOE_IR_NONE;
            }
            instruction->result = next_value(lowerer);
            instruction->immediate = node->token_kind == JOE_TOK_TRUE ? 1 : 0;
            return instruction->result;
        }
        char buffer[128];
        if (!copy_span_text(lowerer->source, node->span, buffer,
                            sizeof(buffer))) {
            ir_error(lowerer, node->span, "JOE4003",
                     "integer literal cannot be represented in IR");
            return JOE_IR_NONE;
        }
        char compact[128];
        size_t written = 0;
        for (size_t i = 0; buffer[i] != '\0'; ++i) {
            if (buffer[i] != '_') {
                compact[written++] = buffer[i];
            }
        }
        compact[written] = '\0';
        char *end = NULL;
        long value = strtol(compact, &end, 0);
        if (end == compact) {
            ir_error(lowerer, node->span, "JOE4004",
                     "invalid integer literal for C backend");
            return JOE_IR_NONE;
        }
        JoeIrInstruction *instruction = add_instruction(lowerer,
                                                         JOE_IR_CONST_I32);
        if (instruction == NULL) {
            return JOE_IR_NONE;
        }
        instruction->result = next_value(lowerer);
        instruction->immediate = (int32_t)value;
        return instruction->result;
    }
    if (node->kind == JOE_AST_NAME) {
        JoeIrValue value = lookup_local(lowerer, node->span);
        if (value == JOE_IR_NONE) {
            ir_error(lowerer, node->span, "JOE4005",
                     "name is not available to the basic IR backend");
        }
        return value;
    }
    if (node->kind == JOE_AST_CALL) {
        return lower_call(lowerer, ast, id);
    }
    if (node->kind == JOE_AST_UNARY && node->token_kind == JOE_TOK_MINUS) {
        JoeIrValue operand = lower_expression(lowerer, ast, first_child(ast, id));
        JoeIrInstruction *instruction = add_instruction(lowerer, JOE_IR_NEG_I32);
        if (instruction == NULL) {
            return JOE_IR_NONE;
        }
        instruction->left = operand;
        instruction->result = next_value(lowerer);
        return instruction->result;
    }
    if (node->kind == JOE_AST_BINARY &&
        (node->token_kind == JOE_TOK_PLUS || node->token_kind == JOE_TOK_MINUS ||
         node->token_kind == JOE_TOK_STAR || node->token_kind == JOE_TOK_SLASH)) {
        JoeIrOpcode opcode = node->token_kind == JOE_TOK_PLUS ? JOE_IR_ADD_I32 :
            node->token_kind == JOE_TOK_MINUS ? JOE_IR_SUB_I32 :
            node->token_kind == JOE_TOK_STAR ? JOE_IR_MUL_I32 : JOE_IR_DIV_I32;
        JoeAstId left = first_child(ast, id);
        JoeIrValue left_value = lower_expression(lowerer, ast, left);
        JoeIrValue right_value = lower_expression(lowerer, ast, next_child(ast, left));
        JoeIrInstruction *instruction = add_instruction(lowerer, opcode);
        if (instruction == NULL) {
            return JOE_IR_NONE;
        }
        instruction->left = left_value;
        instruction->right = right_value;
        instruction->result = next_value(lowerer);
        return instruction->result;
    }
    if (node->kind == JOE_AST_BINARY &&
        (node->token_kind == JOE_TOK_EQUAL_EQUAL ||
         node->token_kind == JOE_TOK_BANG_EQUAL ||
         node->token_kind == JOE_TOK_LESS ||
         node->token_kind == JOE_TOK_LESS_EQUAL ||
         node->token_kind == JOE_TOK_GREATER ||
         node->token_kind == JOE_TOK_GREATER_EQUAL ||
         node->token_kind == JOE_TOK_AND_AND ||
         node->token_kind == JOE_TOK_OR_OR)) {
        JoeIrOpcode opcode = node->token_kind == JOE_TOK_EQUAL_EQUAL ?
            JOE_IR_EQ_I32 : node->token_kind == JOE_TOK_BANG_EQUAL ?
            JOE_IR_NE_I32 : node->token_kind == JOE_TOK_LESS ?
            JOE_IR_LT_I32 : node->token_kind == JOE_TOK_LESS_EQUAL ?
            JOE_IR_LE_I32 : node->token_kind == JOE_TOK_GREATER ?
            JOE_IR_GT_I32 : node->token_kind == JOE_TOK_GREATER_EQUAL ?
            JOE_IR_GE_I32 : node->token_kind == JOE_TOK_AND_AND ?
            JOE_IR_AND_I32 : JOE_IR_OR_I32;
        JoeAstId left = first_child(ast, id);
        JoeIrValue left_value = lower_expression(lowerer, ast, left);
        JoeIrValue right_value = lower_expression(lowerer, ast, next_child(ast, left));
        JoeIrInstruction *instruction = add_instruction(lowerer, opcode);
        if (instruction == NULL) {
            return JOE_IR_NONE;
        }
        instruction->left = left_value;
        instruction->right = right_value;
        instruction->result = next_value(lowerer);
        return instruction->result;
    }
    ir_error(lowerer, node->span, "JOE4006",
             "construct is not supported by the basic C backend");
    return JOE_IR_NONE;
}

static bool lower_statement(Lowerer *lowerer, const JoeAst *ast, JoeAstId id) {
    const JoeAstNode *node = &ast->nodes[id - 1];
    if (node->kind == JOE_AST_LET) {
        JoeIrValue value = lower_expression(lowerer, ast, first_child(ast, id));
        return add_local(lowerer, node->name_span, value);
    }
    if (node->kind == JOE_AST_RETURN) {
        JoeIrValue value = lower_expression(lowerer, ast, first_child(ast, id));
        JoeIrInstruction *instruction =
            add_instruction(lowerer, JOE_IR_RETURN_I32);
        if (instruction == NULL) {
            return false;
        }
        instruction->left = value;
        return true;
    }
    if (node->kind == JOE_AST_EXPR_STMT) {
        JoeAstId expression = first_child(ast, id);
        if (expression != JOE_AST_NONE &&
            ast->nodes[expression - 1].kind == JOE_AST_IF) {
            return lower_statement(lowerer, ast, expression);
        }
        (void)lower_expression(lowerer, ast, expression);
        return true;
    }
    if (node->kind == JOE_AST_IF) {
        JoeAstId condition = first_child(ast, id);
        JoeIrValue condition_value = lower_expression(lowerer, ast, condition);
        JoeIrInstruction *begin = add_instruction(lowerer, JOE_IR_IF_BEGIN);
        if (begin == NULL) {
            return false;
        }
        begin->left = condition_value;
        JoeAstId then_block = next_child(ast, condition);
        for (JoeAstId statement = first_child(ast, then_block);
             statement != JOE_AST_NONE; statement = next_child(ast, statement)) {
            if (!lower_statement(lowerer, ast, statement)) {
                return false;
            }
        }
        JoeAstId else_node = next_child(ast, then_block);
        if (else_node != JOE_AST_NONE) {
            JoeIrInstruction *else_instruction =
                add_instruction(lowerer, JOE_IR_ELSE);
            if (else_instruction == NULL) {
                return false;
            }
            if (ast->nodes[else_node - 1].kind == JOE_AST_BLOCK) {
                for (JoeAstId statement = first_child(ast, else_node);
                     statement != JOE_AST_NONE;
                     statement = next_child(ast, statement)) {
                    if (!lower_statement(lowerer, ast, statement)) {
                        return false;
                    }
                }
            } else {
                ir_error(lowerer, ast->nodes[else_node - 1].span, "JOE4012",
                         "else-if is not supported by the basic IR backend");
                return false;
            }
        }
        return add_instruction(lowerer, JOE_IR_IF_END) != NULL;
    }
    if (node->kind == JOE_AST_WHILE) {
        JoeAstId condition = first_child(ast, id);
        JoeIrValue condition_value = lower_expression(lowerer, ast, condition);
        JoeIrInstruction *begin = add_instruction(lowerer, JOE_IR_WHILE_BEGIN);
        if (begin == NULL) {
            return false;
        }
        begin->left = condition_value;
        ++lowerer->loop_depth;
        JoeAstId body = next_child(ast, condition);
        for (JoeAstId statement = first_child(ast, body);
             statement != JOE_AST_NONE; statement = next_child(ast, statement)) {
            if (!lower_statement(lowerer, ast, statement)) {
                --lowerer->loop_depth;
                return false;
            }
        }
        --lowerer->loop_depth;
        return add_instruction(lowerer, JOE_IR_WHILE_END) != NULL;
    }
    if (node->kind == JOE_AST_BREAK || node->kind == JOE_AST_CONTINUE) {
        if (lowerer->loop_depth == 0) {
            ir_error(lowerer, node->span, "JOE4013",
                     "loop control is only valid inside a loop");
            return false;
        }
        return add_instruction(lowerer, node->kind == JOE_AST_BREAK ?
                               JOE_IR_BREAK : JOE_IR_CONTINUE) != NULL;
    }
    ir_error(lowerer, node->span, "JOE4010",
             "statement is not supported by the basic C backend");
    return false;
}

static bool lower_function(const JoeSource *source, const JoeAst *ast,
                           JoeAstId id, JoeIrFunction *function,
                           JoeDiagnosticBag *diagnostics) {
    Lowerer lowerer = {0};
    lowerer.source = source;
    lowerer.function = function;
    lowerer.diagnostics = diagnostics;
    const JoeAstNode *node = &ast->nodes[id - 1];
    if (!copy_span_text(source, node->name_span, function->name,
                        sizeof(function->name))) {
        ir_error(&lowerer, node->span, "JOE4007",
                 "function has no representable name");
        return false;
    }
    JoeAstId block = JOE_AST_NONE;
    for (JoeAstId child = first_child(ast, id); child != JOE_AST_NONE;
         child = next_child(ast, child)) {
        const JoeAstNode *child_node = &ast->nodes[child - 1];
        if (child_node->kind == JOE_AST_PARAM) {
            if (function->parameter_count == JOE_IR_MAX_PARAMS ||
                !copy_span_text(source, child_node->name_span,
                                function->parameters[function->parameter_count],
                                sizeof(function->parameters[0]))) {
                ir_error(&lowerer, child_node->span, "JOE4008",
                         "too many or invalid function parameters");
                return false;
            }
            JoeIrInstruction *parameter = add_instruction(&lowerer, JOE_IR_PARAM);
            if (parameter == NULL) {
                return false;
            }
            parameter->result = next_value(&lowerer);
            add_local(&lowerer, child_node->name_span, parameter->result);
            ++function->parameter_count;
        } else if (child_node->kind == JOE_AST_BLOCK) {
            block = child;
        }
    }
    if (block == JOE_AST_NONE) {
        ir_error(&lowerer, node->span, "JOE4009", "function has no body");
        return false;
    }
    for (JoeAstId statement = first_child(ast, block);
         statement != JOE_AST_NONE; statement = next_child(ast, statement)) {
        const JoeAstNode *statement_node = &ast->nodes[statement - 1];
        if (!lower_statement(&lowerer, ast, statement)) {
            if (diagnostics->count == 0) {
                ir_error(&lowerer, statement_node->span, "JOE4010",
                         "statement is not supported by the basic C backend");
            }
            return false;
        }
    }
    bool has_return = false;
    for (size_t i = 0; i < function->instruction_count; ++i) {
        has_return |= function->instructions[i].opcode == JOE_IR_RETURN_I32;
    }
    if (!has_return) {
        JoeIrInstruction *constant = add_instruction(&lowerer, JOE_IR_CONST_I32);
        if (constant == NULL) {
            return false;
        }
        constant->result = next_value(&lowerer);
        constant->immediate = 0;
        JoeIrInstruction *instruction =
            add_instruction(&lowerer, JOE_IR_RETURN_I32);
        if (instruction == NULL) {
            return false;
        }
        instruction->left = constant->result;
    }
    return diagnostics->count == 0;
}

void joe_ir_init(JoeIrModule *module) {
    memset(module, 0, sizeof(*module));
}

bool joe_ir_build(const JoeSource *source, const JoeAst *ast,
                  JoeIrModule *module, JoeDiagnosticBag *diagnostics) {
    joe_ir_init(module);
    for (JoeAstId child = first_child(ast, ast->root);
         child != JOE_AST_NONE; child = next_child(ast, child)) {
        JoeAstKind kind = ast->nodes[child - 1].kind;
        JoeAstId function = child;
        if (kind == JOE_AST_UNSAFE) {
            function = first_child(ast, child);
            kind = function == JOE_AST_NONE ? JOE_AST_ERROR :
                ast->nodes[function - 1].kind;
        }
        if (kind != JOE_AST_FN) {
            continue;
        }
        if (module->function_count == JOE_IR_MAX_FUNCTIONS) {
            joe_diagnostics_add(diagnostics, JOE_DIAG_ERROR, "JOE4011",
                                ast->nodes[child - 1].span,
                                "IR module has too many functions");
            return false;
        }
        JoeIrFunction *ir_function = &module->functions[module->function_count++];
        memset(ir_function, 0, sizeof(*ir_function));
        if (!lower_function(source, ast, function, ir_function, diagnostics)) {
            return false;
        }
    }
    return diagnostics->count == 0;
}

const char *joe_ir_opcode_name(JoeIrOpcode opcode) {
    switch (opcode) {
    case JOE_IR_PARAM: return "param";
    case JOE_IR_CONST_I32: return "const.i32";
    case JOE_IR_ADD_I32: return "add.i32";
    case JOE_IR_SUB_I32: return "sub.i32";
    case JOE_IR_MUL_I32: return "mul.i32";
    case JOE_IR_DIV_I32: return "div.i32";
    case JOE_IR_NEG_I32: return "neg.i32";
    case JOE_IR_EQ_I32: return "eq.i32";
    case JOE_IR_NE_I32: return "ne.i32";
    case JOE_IR_LT_I32: return "lt.i32";
    case JOE_IR_LE_I32: return "le.i32";
    case JOE_IR_GT_I32: return "gt.i32";
    case JOE_IR_GE_I32: return "ge.i32";
    case JOE_IR_AND_I32: return "and.i32";
    case JOE_IR_OR_I32: return "or.i32";
    case JOE_IR_CALL: return "call";
    case JOE_IR_RETURN_I32: return "return.i32";
    case JOE_IR_IF_BEGIN: return "if.begin";
    case JOE_IR_ELSE: return "else";
    case JOE_IR_IF_END: return "if.end";
    case JOE_IR_WHILE_BEGIN: return "while.begin";
    case JOE_IR_WHILE_END: return "while.end";
    case JOE_IR_BREAK: return "break";
    case JOE_IR_CONTINUE: return "continue";
    case JOE_IR_PRINTLN_STRING: return "println.string";
    }
    return "unknown";
}
