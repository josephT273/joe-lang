#ifndef JOE_SOURCE_H
#define JOE_SOURCE_H

#include <stddef.h>

typedef struct {
    const char *name;
    const char *text;
    size_t length;
} JoeSource;

typedef struct {
    size_t start;
    size_t end;
} JoeSpan;

static inline JoeSpan joe_span(size_t start, size_t end) {
    JoeSpan span = {start, end};
    return span;
}

#endif
