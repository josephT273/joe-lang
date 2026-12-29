#ifndef JOE_SEMA_H
#define JOE_SEMA_H

#include <stdbool.h>
#include "joe/ast.h"
#include "joe/diagnostic.h"
#include "joe/source.h"

bool joe_check(const JoeSource *source, const JoeAst *ast,
               JoeDiagnosticBag *diagnostics);

#endif
