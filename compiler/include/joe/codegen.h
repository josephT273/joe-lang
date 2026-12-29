#ifndef JOE_CODEGEN_H
#define JOE_CODEGEN_H

#include <stdbool.h>
#include <stdio.h>
#include "joe/diagnostic.h"
#include "joe/ir.h"

bool joe_codegen_c(const JoeIrModule *module, FILE *output,
                   JoeDiagnosticBag *diagnostics);

#endif
