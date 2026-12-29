#include "joe/codegen.h"

#include <stdio.h>

static void codegen_error(JoeDiagnosticBag *diagnostics, const char *message) {
    joe_diagnostics_add(diagnostics, JOE_DIAG_ERROR, "JOE4100", joe_span(0, 0),
                        message);
}

static void value_name(FILE *output, JoeIrValue value) {
    fprintf(output, "v%u", value);
}

bool joe_codegen_c(const JoeIrModule *module, FILE *output,
                   JoeDiagnosticBag *diagnostics) {
    fprintf(output, "#include <stdint.h>\n#include <stdio.h>\n\n");
    for (size_t i = 0; i < module->function_count; ++i) {
        const JoeIrFunction *function = &module->functions[i];
        fprintf(output, "int32_t %s(", function->name);
        for (size_t p = 0; p < function->parameter_count; ++p) {
            if (p != 0) {
                fputs(", ", output);
            }
            fprintf(output, "int32_t %s", function->parameters[p]);
        }
        fputs(") {\n", output);
        size_t parameter_index = 0;
        for (size_t j = 0; j < function->instruction_count; ++j) {
            const JoeIrInstruction *instruction = &function->instructions[j];
            switch (instruction->opcode) {
            case JOE_IR_PARAM:
                fprintf(output, "    int32_t ");
                value_name(output, instruction->result);
                fprintf(output, " = %s;\n", function->parameters[parameter_index++]);
                break;
            case JOE_IR_CONST_I32:
                fputs("    int32_t ", output);
                value_name(output, instruction->result);
                fprintf(output, " = %d;\n", instruction->immediate);
                break;
            case JOE_IR_ADD_I32:
            case JOE_IR_SUB_I32:
            case JOE_IR_MUL_I32:
            case JOE_IR_DIV_I32: {
                const char *operator = instruction->opcode == JOE_IR_ADD_I32 ?
                    " + " : instruction->opcode == JOE_IR_SUB_I32 ? " - " :
                    instruction->opcode == JOE_IR_MUL_I32 ? " * " : " / ";
                fputs("    int32_t ", output);
                value_name(output, instruction->result);
                fputs(" = ", output);
                value_name(output, instruction->left);
                fputs(operator, output);
                value_name(output, instruction->right);
                fputs(";\n", output);
                break;
            }
            case JOE_IR_NEG_I32:
                fputs("    int32_t ", output);
                value_name(output, instruction->result);
                fputs(" = -", output);
                value_name(output, instruction->left);
                fputs(";\n", output);
                break;
            case JOE_IR_EQ_I32:
            case JOE_IR_NE_I32:
            case JOE_IR_LT_I32:
            case JOE_IR_LE_I32:
            case JOE_IR_GT_I32:
            case JOE_IR_GE_I32:
            case JOE_IR_AND_I32:
            case JOE_IR_OR_I32: {
                const char *operator = instruction->opcode == JOE_IR_EQ_I32 ?
                    " == " : instruction->opcode == JOE_IR_NE_I32 ? " != " :
                    instruction->opcode == JOE_IR_LT_I32 ? " < " :
                    instruction->opcode == JOE_IR_LE_I32 ? " <= " :
                    instruction->opcode == JOE_IR_GT_I32 ? " > " :
                    instruction->opcode == JOE_IR_GE_I32 ? " >= " :
                    instruction->opcode == JOE_IR_AND_I32 ? " && " : " || ";
                fputs("    int32_t ", output);
                value_name(output, instruction->result);
                fputs(" = ", output);
                value_name(output, instruction->left);
                fputs(operator, output);
                value_name(output, instruction->right);
                fputs(";\n", output);
                break;
            }
            case JOE_IR_CALL:
                fputs("    int32_t ", output);
                value_name(output, instruction->result);
                fprintf(output, " = %s(", instruction->name);
                for (size_t a = 0; a < instruction->argument_count; ++a) {
                    if (a != 0) {
                        fputs(", ", output);
                    }
                    value_name(output, instruction->args[a]);
                }
                fputs(");\n", output);
                break;
            case JOE_IR_RETURN_I32:
                fputs("    return ", output);
                value_name(output, instruction->left);
                fputs(";\n", output);
                break;
            case JOE_IR_IF_BEGIN:
                fputs("    if (", output);
                value_name(output, instruction->left);
                fputs(") {\n", output);
                break;
            case JOE_IR_ELSE:
                fputs("    } else {\n", output);
                break;
            case JOE_IR_IF_END:
                fputs("    }\n", output);
                break;
            case JOE_IR_WHILE_BEGIN:
                fputs("    while (", output);
                value_name(output, instruction->left);
                fputs(") {\n", output);
                break;
            case JOE_IR_WHILE_END:
                fputs("    }\n", output);
                break;
            case JOE_IR_BREAK:
                fputs("    break;\n", output);
                break;
            case JOE_IR_CONTINUE:
                fputs("    continue;\n", output);
                break;
            case JOE_IR_PRINTLN_STRING:
                if (instruction->immediate != 0) {
                    fprintf(output, "    puts(%s);\n", instruction->name);
                } else {
                    fprintf(output, "    fputs(%s, stdout);\n", instruction->name);
                }
                break;
            default:
                codegen_error(diagnostics, "unknown IR opcode");
                return false;
            }
        }
        fputs("}\n\n", output);
    }
    return diagnostics->count == 0;
}
