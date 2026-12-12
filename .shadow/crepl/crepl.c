#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

// Compile a function definition and load it
bool compile_and_load_function(const char* function_def) {
    char template[] = "/tmp/my_temp_XXXXXX.c";
    int fd = mkstemps(template, 2);
    if (fd == -1) {
        return false;
    }

    write(fd, function_def, strlen(function_def));
    close(fd);
    printf("File name: %s\n", template);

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
            compile_and_load_function(line);
        } else {
            printf("[expression]\n");
        }
    }

    return 0;
}
