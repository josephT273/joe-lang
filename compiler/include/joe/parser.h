#ifndef JOE_PARSER_H
#define JOE_PARSER_H

#include <stdbool.h>
#include "joe/ast.h"
#include "joe/diagnostic.h"
#include "joe/token.h"

bool joe_parse(const JoeSource *source, const JoeTokenArray *tokens,
               JoeAst *ast, JoeDiagnosticBag *diagnostics);

#endif
