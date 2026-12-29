#define _POSIX_C_SOURCE 200809L

#include "joe/driver.h"

#include "joe/codegen.h"
#include "joe/ir.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void driver_error(JoeDiagnosticBag *diagnostics, const char *code,
                         const char *message) {
    joe_diagnostics_add(diagnostics, JOE_DIAG_ERROR, code, joe_span(0, 0),
                        message);
}

static int run_process(char *const argv[]) {
    pid_t child = fork();
    if (child < 0) {
        return -1;
    }
    if (child == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }
    int status = 0;
    if (waitpid(child, &status, 0) < 0) {
        return -1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return 1;
}

static const char *compiler_executable(void) {
    const char *compiler = getenv("JOE_CC");
    if (compiler == NULL || compiler[0] == '\0') {
        compiler = getenv("CC");
    }
    return compiler == NULL || compiler[0] == '\0' ? "cc" : compiler;
}

static bool make_temp_path(char *path, size_t capacity) {
    const char *directory = access("/tmp/opencode", W_OK) == 0 ?
        "/tmp/opencode/joe-c-XXXXXX" : "/tmp/joe-c-XXXXXX";
    if (snprintf(path, capacity, "%s", directory) >= (int)capacity) {
        return false;
    }
    int descriptor = mkstemp(path);
    if (descriptor < 0) {
        return false;
    }
    close(descriptor);
    return true;
}

bool joe_build_native(const JoeSource *source, const JoeAst *ast,
                      const char *output_path, bool run,
                      JoeDiagnosticBag *diagnostics, int *process_status) {
    if (process_status != NULL) {
        *process_status = 0;
    }
    char temporary_path[256];
    if (!make_temp_path(temporary_path, sizeof(temporary_path))) {
        driver_error(diagnostics, "JOE4200",
                     "could not create temporary C source file");
        return false;
    }
    FILE *temporary = fopen(temporary_path, "w");
    if (temporary == NULL) {
        unlink(temporary_path);
        driver_error(diagnostics, "JOE4201",
                     "could not open temporary C source file");
        return false;
    }
    JoeIrModule *module = malloc(sizeof(*module));
    if (module == NULL) {
        fclose(temporary);
        unlink(temporary_path);
        driver_error(diagnostics, "JOE4207", "could not allocate IR module");
        return false;
    }
    joe_ir_init(module);
    bool generated = joe_ir_build(source, ast, module, diagnostics) &&
        joe_codegen_c(module, temporary, diagnostics);
    free(module);
    if (fclose(temporary) != 0) {
        generated = false;
        driver_error(diagnostics, "JOE4202",
                     "could not close temporary C source file");
    }
    if (!generated || diagnostics->count != 0) {
        unlink(temporary_path);
        return false;
    }

    const char *compiler = compiler_executable();
    char *compiler_argv[] = {
        (char *)compiler, (char *)"-x", (char *)"c", (char *)"-std=c17",
        (char *)"-Wall", (char *)"-Wextra", temporary_path, (char *)"-o",
        (char *)output_path, NULL
    };
    int status = run_process(compiler_argv);
    unlink(temporary_path);
    if (status < 0) {
        driver_error(diagnostics, "JOE4203",
                     "could not start the C compiler process");
        return false;
    }
    if (status != 0) {
        driver_error(diagnostics, "JOE4204",
                     "C compiler process failed");
        if (process_status != NULL) {
            *process_status = status;
        }
        return false;
    }
    if (!run) {
        return true;
    }

    char executable_path[512];
    const char *run_path = output_path;
    if (strchr(output_path, '/') == NULL) {
        if (snprintf(executable_path, sizeof(executable_path), "./%s",
                     output_path) >= (int)sizeof(executable_path)) {
            driver_error(diagnostics, "JOE4205",
                         "output path is too long to execute");
            return false;
        }
        run_path = executable_path;
    }
    char *run_argv[] = {(char *)run_path, NULL};
    status = run_process(run_argv);
    if (status < 0) {
        driver_error(diagnostics, "JOE4206",
                     "could not start native executable");
        return false;
    }
    if (process_status != NULL) {
        *process_status = status;
    }
    return true;
}
