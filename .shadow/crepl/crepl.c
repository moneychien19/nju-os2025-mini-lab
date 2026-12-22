#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <dlfcn.h>

static int counter = 0;
static char *declarations = NULL;

void *compile_and_load(const char *code) {
    char c_template[] = "/tmp/crepl_XXXXXX.c";
    int fd = mkstemps(c_template, 2);
    if (fd == -1) {
        return NULL;
    }

    char so_template[sizeof(c_template) + 1];
    snprintf(so_template, sizeof(so_template), "%.*s.so", (int)(strlen(c_template) - 2), c_template);

    write(fd, declarations, declarations ? strlen(declarations) : 0);
    write(fd, code, strlen(code));
    close(fd);

    pid_t pid = fork();
    if (pid == 0) {
        execvp("gcc", (char*[]){"gcc", "-shared", "-fPIC", c_template, "-o", so_template, NULL});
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

        char *pos = strchr(code, '{');
        *pos = '\0';
        declarations = realloc(declarations, strlen(declarations ? declarations : "") + strlen(code) + 1);
        strcpy(declarations + strlen(declarations), code);

        return handle;
    }
}

// Compile a function definition and load it
bool compile_and_load_function(const char* function_def) {
    return compile_and_load(function_def) != NULL;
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
