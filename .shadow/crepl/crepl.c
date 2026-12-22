#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <dlfcn.h>

static int counter = 0;
static char declarations[65536];

void *compile_and_load(const char *code) {
    char c_template[] = "/tmp/crepl_XXXXXX.c";
    int fd = mkstemps(c_template, 2);
    if (fd == -1) {
        return NULL;
    }

    char so_template[sizeof(c_template) + 1];
    snprintf(so_template, sizeof(so_template), "%.*s.so", (int)(strlen(c_template) - 2), c_template);

    write(fd, declarations, strlen(declarations));
    write(fd, code, strlen(code));
    close(fd);

    pid_t pid = fork();
    if (pid == 0) {
        char *argv[] = {
            "gcc", "-shared", "-fPIC",
#ifdef __APPLE__
            // macOS ld rejects undefined symbols in a dylib by default; defer them to dlopen time.
            // GNU ld on Linux already allows this and does not know the flag.
            "-undefined", "dynamic_lookup",
#endif
            c_template, "-o", so_template, NULL,
        };
        execvp("gcc", argv);
        _exit(1);
    } else {
        int status;
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fprintf(stderr, "Compilation failed\n");
            return NULL;
        }
        void *handle = dlopen(so_template, RTLD_NOW | RTLD_GLOBAL);
        if (!handle) {
            fprintf(stderr, "Failed to load shared object: %s\n", dlerror());
            return NULL;
        }

        return handle;
    }
}

// Compile a function definition and load it
bool compile_and_load_function(const char* function_def) {
    void *handle = compile_and_load(function_def);
    if (!handle) {
        return false;
    }

    char *pos = strchr(function_def, '{');
    int keep = pos - function_def;
    size_t len = strlen(declarations);
    snprintf(declarations + len, sizeof(declarations) - len, "%.*s;\n", keep, function_def);

    return true;
}

// Evaluate an expression
bool evaluate_expression(const char* expression, int* result) {
    counter += 1;
    char wrapper_name[64];
    snprintf(wrapper_name, sizeof(wrapper_name), "__expr_wrapper_%d", counter);

    char code[4096];
    snprintf(code, sizeof(code), "int %s() { return %s; }", wrapper_name, expression);

    void *handle = compile_and_load(code);
    if (!handle) {
        return false;
    }
    int (*func)() = dlsym(handle, wrapper_name);
    if (!func) {
        return false;
    }

    *result = func();
    return true;
}

int main() {
    char line[4096];

    while (true) {
        printf("crepl> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }

        // function
        if (strncmp(line, "int ", 4) == 0) {
            printf("[function]\n");
            fflush(stdout);
            bool success = compile_and_load_function(line);
            if (!success) {
                fprintf(stderr, "Failed to compile and load function\n");
            } else {
                printf("OK.\n");
                fflush(stdout);
            }
        }
        // expression
        else {
            printf("[expression]\n");
            fflush(stdout);
            int result;
            if (evaluate_expression(line, &result)) {
                printf("= %d.\n", result);
                fflush(stdout);
            } else {
                fprintf(stderr, "Failed to evaluate expression\n");
            }
        }
    }

    return 0;
}
