#ifndef JOE_IR_H
#define JOE_IR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "joe/ast.h"
#include "joe/diagnostic.h"
#include "joe/source.h"

typedef unsigned JoeIrValue;
#define JOE_IR_NONE ((JoeIrValue)0)

typedef enum {
    JOE_IR_PARAM,
    JOE_IR_CONST_I32,
    JOE_IR_ADD_I32,
    JOE_IR_SUB_I32,
    JOE_IR_MUL_I32,
    JOE_IR_DIV_I32,
    JOE_IR_NEG_I32,
    JOE_IR_EQ_I32,
    JOE_IR_NE_I32,
    JOE_IR_LT_I32,
    JOE_IR_LE_I32,
    JOE_IR_GT_I32,
    JOE_IR_GE_I32,
    JOE_IR_AND_I32,
    JOE_IR_OR_I32,
    JOE_IR_CALL,
    JOE_IR_RETURN_I32,
    JOE_IR_IF_BEGIN,
    JOE_IR_ELSE,
    JOE_IR_IF_END,
    JOE_IR_WHILE_BEGIN,
    JOE_IR_WHILE_END,
    JOE_IR_BREAK,
    JOE_IR_CONTINUE,
    JOE_IR_PRINTLN_STRING
} JoeIrOpcode;

#define JOE_IR_MAX_INSTRUCTIONS 512
#define JOE_IR_MAX_FUNCTIONS 64
#define JOE_IR_MAX_PARAMS 16
#define JOE_IR_MAX_ARGS 16

typedef struct {
    JoeIrOpcode opcode;
    JoeIrValue result;
    JoeIrValue left;
    JoeIrValue right;
    int32_t immediate;
    char name[64];
    JoeIrValue args[JOE_IR_MAX_ARGS];
    size_t argument_count;
} JoeIrInstruction;

typedef struct {
    char name[64];
    char parameters[JOE_IR_MAX_PARAMS][64];
    size_t parameter_count;
    JoeIrInstruction instructions[JOE_IR_MAX_INSTRUCTIONS];
    size_t instruction_count;
    JoeIrValue next_value;
} JoeIrFunction;

typedef struct {
    JoeIrFunction functions[JOE_IR_MAX_FUNCTIONS];
    size_t function_count;
} JoeIrModule;

void joe_ir_init(JoeIrModule *module);
bool joe_ir_build(const JoeSource *source, const JoeAst *ast,
                  JoeIrModule *module, JoeDiagnosticBag *diagnostics);
const char *joe_ir_opcode_name(JoeIrOpcode opcode);

#endif
