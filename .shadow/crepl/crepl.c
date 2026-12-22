#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <dlfcn.h>

static int counter = 0;

bool compile_and_load(const char *code) {
    char c_template[] = "/tmp/crepl_XXXXXX.c";
    int fd = mkstemps(c_template, 2);
    if (fd == -1) {
        return false;
    }

    char so_template[sizeof(c_template) + 1];
    snprintf(so_template, sizeof(so_template), "%.*s.so", (int)(strlen(c_template) - 2), c_template);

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
            return false;
        }
        if (!dlopen(so_template, RTLD_NOW | RTLD_GLOBAL)) {
            fprintf(stderr, "Failed to load shared object: %s\n", dlerror());
            return false;
        }
        return true;
    }
}

// Compile a function definition and load it
bool compile_and_load_function(const char* function_def) {
    return compile_and_load(function_def);
}

// Evaluate an expression
bool evaluate_expression(const char* expression, int* result) {
    
    return false;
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
        }
    }

    return 0;
}
