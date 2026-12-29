#include "joe/diagnostic.h"

#include <stdio.h>
#include <string.h>

void joe_diagnostics_init(JoeDiagnosticBag *bag) {
    bag->count = 0;
    bag->overflowed = false;
}

void joe_diagnostics_add(JoeDiagnosticBag *bag, JoeDiagnosticSeverity severity,
                         const char *code, JoeSpan span, const char *message) {
    if (bag->count == JOE_MAX_DIAGNOSTICS) {
        bag->overflowed = true;
        return;
    }
    JoeDiagnostic *diagnostic = &bag->items[bag->count++];
    diagnostic->severity = severity;
    diagnostic->span = span;
    (void)snprintf(diagnostic->code, sizeof(diagnostic->code), "%s", code);
    (void)snprintf(diagnostic->message, sizeof(diagnostic->message), "%s",
                   message);
}

size_t joe_source_line(const JoeSource *source, size_t offset) {
    size_t line = 1;
    size_t limit = offset < source->length ? offset : source->length;
    for (size_t i = 0; i < limit; ++i) {
        if (source->text[i] == '\n') {
            ++line;
        }
    }
    return line;
}

size_t joe_source_column(const JoeSource *source, size_t offset) {
    size_t limit = offset < source->length ? offset : source->length;
    size_t column = 1;
    for (size_t i = limit; i > 0; --i) {
        if (source->text[i - 1] == '\n') {
            break;
        }
        ++column;
    }
    return column;
}

void joe_diagnostics_print(const JoeSource *source,
                           const JoeDiagnosticBag *bag) {
    for (size_t i = 0; i < bag->count; ++i) {
        const JoeDiagnostic *d = &bag->items[i];
        const char *severity = d->severity == JOE_DIAG_ERROR ? "error" :
            d->severity == JOE_DIAG_WARNING ? "warning" : "note";
        printf("%s:%zu:%zu: %s[%s]: %s\n", source->name,
               joe_source_line(source, d->span.start),
               joe_source_column(source, d->span.start), severity, d->code,
               d->message);
    }
    if (bag->overflowed) {
        printf("%s: error[JOE0000]: too many diagnostics\n", source->name);
    }
}

static const char *severity_name(JoeDiagnosticSeverity severity) {
    return severity == JOE_DIAG_ERROR ? "error" :
        severity == JOE_DIAG_WARNING ? "warning" : "note";
}

static void print_json_string(const char *text) {
    putchar('"');
    for (const char *cursor = text; *cursor != '\0'; ++cursor) {
        if (*cursor == '"' || *cursor == '\\') {
            putchar('\\');
        }
        if (*cursor == '\n') {
            fputs("\\n", stdout);
        } else if (*cursor == '\r') {
            fputs("\\r", stdout);
        } else if (*cursor == '\t') {
            fputs("\\t", stdout);
        } else {
            putchar(*cursor);
        }
    }
    putchar('"');
}

void joe_diagnostics_print_json(const JoeSource *source,
                                const JoeDiagnosticBag *bag) {
    putchar('[');
    for (size_t i = 0; i < bag->count; ++i) {
        const JoeDiagnostic *d = &bag->items[i];
        if (i != 0) {
            putchar(',');
        }
        printf("{\"file\":");
        print_json_string(source->name);
        printf(",\"line\":%zu,\"column\":%zu,\"severity\":",
               joe_source_line(source, d->span.start),
               joe_source_column(source, d->span.start));
        print_json_string(severity_name(d->severity));
        printf(",\"code\":");
        print_json_string(d->code);
        printf(",\"message\":");
        print_json_string(d->message);
        printf(",\"start\":%zu,\"end\":%zu}", d->span.start, d->span.end);
    }
    if (bag->overflowed) {
        if (bag->count != 0) {
            putchar(',');
        }
        printf("{\"file\":");
        print_json_string(source->name);
        printf(",\"line\":1,\"column\":1,\"severity\":\"error\","
               "\"code\":\"JOE0000\",\"message\":\"too many diagnostics\","
               "\"start\":0,\"end\":0}");
    }
    puts("]");
}
