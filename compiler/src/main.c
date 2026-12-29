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
    bool build = false;
    bool run = false;
    const char *path = NULL;
    const char *requested_output = NULL;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--json") == 0) {
            json = true;
        } else if (strcmp(argv[i], "--emit-c") == 0) {
            emit_c = true;
        } else if (strcmp(argv[i], "--build") == 0) {
            build = true;
        } else if (strcmp(argv[i], "--run") == 0) {
            run = true;
            build = true;
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            requested_output = argv[++i];
        } else if (path == NULL) {
            path = argv[i];
        } else {
            fprintf(stderr, "usage: joec [--json|--emit-c|--build|--run] "
                    "[-o output] <source.joe>\n");
            return 2;
        }
    }
    if (path == NULL) {
        fprintf(stderr, "usage: joec [--json|--emit-c|--build|--run] "
                "[-o output] <source.joe>\n");
        return 2;
    }
    if ((json && emit_c) || (emit_c && (build || run))) {
        fprintf(stderr, "joec: incompatible output modes\n");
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
    int process_status = 0;
    if (emit_c && success) {
        JoeIrModule *module = malloc(sizeof(*module));
        if (module == NULL) {
            joe_diagnostics_add(&diagnostics, JOE_DIAG_ERROR, "JOE4207",
                                joe_span(0, 0), "could not allocate IR module");
            success = false;
        } else {
            joe_ir_init(module);
            success = joe_ir_build(&source, &ast, module, &diagnostics) &&
                joe_codegen_c(module, stdout, &diagnostics);
            free(module);
        }
    } else if (build && success) {
        char default_output[512];
        if (requested_output == NULL) {
            const char *base = strrchr(path, '/');
            base = base == NULL ? path : base + 1;
            if (snprintf(default_output, sizeof(default_output), "%s", base) >=
                (int)sizeof(default_output)) {
                fprintf(stderr, "joec: source path is too long\n");
                joe_ast_free(&ast);
                joe_tokens_free(&tokens);
                free(text);
                return 2;
            }
            char *extension = strrchr(default_output, '.');
            if (extension != NULL && strcmp(extension, ".joe") == 0) {
                *extension = '\0';
            }
            requested_output = default_output;
        }
        success = joe_build_native(&source, &ast, requested_output, run,
                                   &diagnostics, &process_status);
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
    if (run && success && process_status != 0) {
        return process_status;
    }
    return success ? 0 : 1;
}
