#ifndef JOE_DIAGNOSTIC_H
#define JOE_DIAGNOSTIC_H

#include <stdbool.h>
#include <stddef.h>
#include "joe/source.h"

typedef enum {
    JOE_DIAG_ERROR,
    JOE_DIAG_WARNING,
    JOE_DIAG_NOTE
} JoeDiagnosticSeverity;

typedef struct {
    JoeDiagnosticSeverity severity;
    char code[16];
    char message[256];
    JoeSpan span;
} JoeDiagnostic;

#define JOE_MAX_DIAGNOSTICS 128

typedef struct {
    JoeDiagnostic items[JOE_MAX_DIAGNOSTICS];
    size_t count;
    bool overflowed;
} JoeDiagnosticBag;

void joe_diagnostics_init(JoeDiagnosticBag *bag);
void joe_diagnostics_add(JoeDiagnosticBag *bag, JoeDiagnosticSeverity severity,
                         const char *code, JoeSpan span, const char *message);
size_t joe_source_line(const JoeSource *source, size_t offset);
size_t joe_source_column(const JoeSource *source, size_t offset);
void joe_diagnostics_print(const JoeSource *source, const JoeDiagnosticBag *bag);
void joe_diagnostics_print_json(const JoeSource *source,
                                const JoeDiagnosticBag *bag);

#endif
