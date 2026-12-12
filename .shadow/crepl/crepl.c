#include <stdio.h>
#include <stdbool.h>
#include <string.h>

// Compile a function definition and load it
bool compile_and_load_function(const char* function_def) {
    return false;
}

// Evaluate an expression
bool evaluate_expression(const char* expression, int* result) {
    return false;
}

int main() {
    char line[256];

    printf("crepl> ");
    fflush(stdout);
    fgets(line, sizeof(line), stdin);

    if (strncmp(line, "int ", 4) == 0) {
        printf("[function]");
    } else {
        printf("[expression]");
    }

    return 0;
}
