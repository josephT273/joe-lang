#include "joe/compiler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    long size = ftell(file);
    if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    char *text = malloc((size_t)size + 1);
    if (text == NULL || fread(text, 1, (size_t)size, file) != (size_t)size) {
        free(text);
        fclose(file);
        return NULL;
    }
    text[size] = '\0';
    fclose(file);
    *length = (size_t)size;
    return text;
}

int main(int argc, char **argv) {
    bool json = false;
    bool emit_c = false;
    const char *path = NULL;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--json") == 0) {
            json = true;
        } else if (strcmp(argv[i], "--emit-c") == 0) {
            emit_c = true;
        } else if (path == NULL) {
            path = argv[i];
        } else {
            fprintf(stderr, "usage: joec [--json|--emit-c] <source.joe>\n");
            return 2;
        }
    }
    if (path == NULL) {
        fprintf(stderr, "usage: joec [--json|--emit-c] <source.joe>\n");
        return 2;
    }
    if (json && emit_c) {
        fprintf(stderr, "joec: --json and --emit-c cannot be combined\n");
        return 2;
    }
    size_t length = 0;
    char *text = read_file(path, &length);
    if (text == NULL) {
        fprintf(stderr, "joec: could not read '%s'\n", path);
        return 2;
    }
    JoeSource source = {path, text, length};
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    joe_lex(&source, &tokens, &diagnostics);
    JoeAst ast;
    joe_ast_init(&ast);
    joe_parse(&source, &tokens, &ast, &diagnostics);
    if (diagnostics.count == 0) {
        joe_check(&source, &ast, &diagnostics);
    }
    bool success = diagnostics.count == 0;
    if (emit_c && success) {
        JoeIrModule module;
        joe_ir_init(&module);
        success = joe_ir_build(&source, &ast, &module, &diagnostics) &&
            joe_codegen_c(&module, stdout, &diagnostics);
    }
    if (!success || !emit_c) {
        if (json) {
            joe_diagnostics_print_json(&source, &diagnostics);
        } else {
            joe_diagnostics_print(&source, &diagnostics);
        }
    }
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
    free(text);
    return success ? 0 : 1;
}
