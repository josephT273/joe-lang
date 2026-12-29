#include "joe/compiler.h"

#include <stdio.h>
#include <stdlib.h>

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
    if (argc != 2) {
        fprintf(stderr, "usage: joec <source.joe>\n");
        return 2;
    }
    size_t length = 0;
    char *text = read_file(argv[1], &length);
    if (text == NULL) {
        fprintf(stderr, "joec: could not read '%s'\n", argv[1]);
        return 2;
    }
    JoeSource source = {argv[1], text, length};
    JoeDiagnosticBag diagnostics;
    joe_diagnostics_init(&diagnostics);
    JoeTokenArray tokens;
    joe_lex(&source, &tokens, &diagnostics);
    JoeAst ast;
    joe_ast_init(&ast);
    joe_parse(&source, &tokens, &ast, &diagnostics);
    joe_diagnostics_print(&source, &diagnostics);
    bool success = diagnostics.count == 0;
    joe_ast_free(&ast);
    joe_tokens_free(&tokens);
    free(text);
    return success ? 0 : 1;
}
