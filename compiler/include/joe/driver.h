#ifndef JOE_DRIVER_H
#define JOE_DRIVER_H

#include <stdbool.h>
#include "joe/ast.h"
#include "joe/diagnostic.h"
#include "joe/source.h"

bool joe_build_native(const JoeSource *source, const JoeAst *ast,
                      const char *output_path, bool run,
                      JoeDiagnosticBag *diagnostics, int *process_status);

#endif
