#include "joe/compiler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define joe_mkdir(path) _mkdir(path)
#define joe_getcwd(buffer, size) _getcwd(buffer, size)
#else
#include <unistd.h>
#define joe_mkdir(path) mkdir(path, 0755)
#define joe_getcwd(buffer, size) getcwd(buffer, size)
#endif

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

static bool joe_directory_exists(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

static bool joe_make_directory(const char *path) {
    if (joe_mkdir(path) == 0 || errno == EEXIST) {
        return joe_directory_exists(path);
    }
    return false;
}

static bool joe_write_new_file(const char *path, const char *contents) {
    FILE *file = fopen(path, "wx");
    if (file == NULL) {
        return false;
    }
    size_t length = strlen(contents);
    bool success = fwrite(contents, 1, length, file) == length;
    if (fclose(file) != 0) {
        success = false;
    }
    return success;
}

static bool joe_valid_project_name(const char *name) {
    if (name == NULL || name[0] == '\0') {
        return false;
    }
    for (const char *cursor = name; *cursor != '\0'; ++cursor) {
        if (!((*cursor >= 'A' && *cursor <= 'Z') ||
              (*cursor >= 'a' && *cursor <= 'z') ||
              (*cursor >= '0' && *cursor <= '9') || *cursor == '_' ||
              *cursor == '-' || *cursor == '.')) {
            return false;
        }
    }
    return true;
}

static bool joe_module_name(const char *project_name, char *output,
                            size_t capacity) {
    size_t written = 0;
    if (project_name[0] >= '0' && project_name[0] <= '9') {
        if (capacity < 2) {
            return false;
        }
        output[written++] = '_';
    }
    for (const char *cursor = project_name; *cursor != '\0'; ++cursor) {
        if (written + 1 >= capacity) {
            return false;
        }
        output[written++] =
            ((*cursor >= 'A' && *cursor <= 'Z') ||
             (*cursor >= 'a' && *cursor <= 'z') ||
             (*cursor >= '0' && *cursor <= '9') || *cursor == '_') ?
            *cursor : '_';
    }
    output[written] = '\0';
    return written != 0;
}

static const char *joe_path_name(const char *path) {
    const char *slash = strrchr(path, '/');
#ifdef _WIN32
    const char *backslash = strrchr(path, '\\');
    if (backslash != NULL && (slash == NULL || backslash > slash)) {
        slash = backslash;
    }
#endif
    return slash == NULL ? path : slash + 1;
}

static int joe_scaffold(const char *command, const char *requested_path) {
    const bool is_new = strcmp(command, "new") == 0;
    const char *root = requested_path == NULL ? "." : requested_path;
    char current_directory[1024];
    const char *name = joe_path_name(root);
    if (!is_new && (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)) {
        if (joe_getcwd(current_directory, sizeof(current_directory)) == NULL) {
            fprintf(stderr, "joec init: could not determine current directory\n");
            return 2;
        }
        name = joe_path_name(current_directory);
    }
    if (!joe_valid_project_name(name)) {
        fprintf(stderr, "joec %s: project name '%s' must be a valid Joe "
                "identifier\n", command, name);
        return 2;
    }
    if (is_new) {
        if (!joe_make_directory(root)) {
            fprintf(stderr, "joec new: could not create directory '%s'%s\n",
                    root, errno == EEXIST ? " (already exists)" : "");
            return 2;
        }
    } else if (!joe_directory_exists(root)) {
        fprintf(stderr, "joec init: directory '%s' does not exist\n", root);
        return 2;
    }

    char source_directory[1024];
    char manifest[1024];
    char source[1024];
    char readme[1024];
    char ignore[1024];
    if (snprintf(source_directory, sizeof(source_directory), "%s/src", root) >=
            (int)sizeof(source_directory) ||
        snprintf(manifest, sizeof(manifest), "%s/joe.toml", root) >=
            (int)sizeof(manifest) ||
        snprintf(source, sizeof(source), "%s/src/main.joe", root) >=
            (int)sizeof(source) ||
        snprintf(readme, sizeof(readme), "%s/README.md", root) >=
            (int)sizeof(readme) ||
        snprintf(ignore, sizeof(ignore), "%s/.gitignore", root) >=
            (int)sizeof(ignore)) {
        fprintf(stderr, "joec %s: project path is too long\n", command);
        return 2;
    }
    if (!joe_make_directory(source_directory)) {
        fprintf(stderr, "joec %s: could not create '%s'\n", command,
                source_directory);
        return 2;
    }

    char manifest_text[512];
    char readme_text[512];
    char source_text[512];
    char module_name[256];
    if (!joe_module_name(name, module_name, sizeof(module_name))) {
        fprintf(stderr, "joec %s: project name is too long\n", command);
        return 2;
    }
    (void)snprintf(manifest_text, sizeof(manifest_text),
                   "[package]\nname = \"%s\"\nversion = \"0.1.0\"\n"
                   "edition = \"0.1\"\n", name);
    (void)snprintf(source_text, sizeof(source_text),
                   "module %s\n\nfn main() -> i32 {\n    return 0\n}\n",
                   module_name);
    (void)snprintf(readme_text, sizeof(readme_text),
                   "# %s\n\nA Joe project.\n\n## Build\n\n"
                   "```sh\njoec --build src/main.joe -o %s\n```\n",
                   name, name);
    const char *files[] = {manifest, source, readme, ignore};
    const char *contents[] = {manifest_text, source_text, readme_text,
                              "/build/\n"};
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        if (!joe_write_new_file(files[i], contents[i])) {
            if (errno == EEXIST) {
                fprintf(stderr, "joec %s: refusing to overwrite '%s'\n",
                        command, files[i]);
            } else {
                fprintf(stderr, "joec %s: could not write '%s'\n",
                        command, files[i]);
            }
            return 2;
        }
    }
    printf("Created Joe project '%s'\n", root);
    printf("Next steps:\n  cd %s\n  joec --run src/main.joe\n", root);
    return 0;
}

static void print_usage(void) {
    fprintf(stderr, "usage:\n"
            "  joec new <name>\n"
            "  joec init [directory]\n"
            "  joec [--json|--emit-c|--build|--run] [-o output] <source.joe>\n");
}

int main(int argc, char **argv) {
    bool json = false;
    bool emit_c = false;
    bool build = false;
    bool run = false;
    const char *path = NULL;
    const char *requested_output = NULL;
    if (argc >= 2 && (strcmp(argv[1], "new") == 0 ||
                      strcmp(argv[1], "init") == 0)) {
        if (argc > 3 || (strcmp(argv[1], "new") == 0 && argc != 3)) {
            print_usage();
            return 2;
        }
        return joe_scaffold(argv[1], argc == 3 ? argv[2] : ".");
    }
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
            print_usage();
            return 2;
        }
    }
    if (path == NULL) {
        print_usage();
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
