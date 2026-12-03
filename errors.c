#include <stdio.h>
#include <stdarg.h>
#include "errors.h"

static int n_errors = 0;

void report_error(int line, const char *fmt, ...) {
    va_list args;

    fprintf(stderr, "Line %d: ", line);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");

    n_errors++;
}

int error_count(void) {
    return n_errors;
}
