#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

// Compile a function definition and load it
bool compile_and_load_function(const char* function_def) {
    char c_template[] = "/tmp/crepl_XXXXXX.c";
    char so_template[] = strncpy(malloc(strlen(c_template) + 3), c_template, strlen(c_template) + 1);
    so_template[strlen(so_template) - 1] = 'o';
    so_template[strlen(so_template) - 2] = 's';

    int fd = mkstemps(c_template, 2);
    if (fd == -1) {
        return false;
    }

    write(fd, function_def, strlen(function_def));
    close(fd);

    pid_t pid = fork();
    if (pid == 0) {
        execvp("gcc", (char*[]){"gcc", "-shared", "-fPIC", c_template, "-o", so_template, NULL});
        _exit(1);
    } else {
        int status;
        waitpid(pid, &status, 0);
        return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }

    return true;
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
        } else {
            printf("[expression]\n");
            fflush(stdout);
        }
    }

    return 0;
}
