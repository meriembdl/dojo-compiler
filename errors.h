#ifndef ERRORS_H
#define ERRORS_H

/* Prints "Line N: message" to stderr and counts the error. */
void report_error(int line, const char *fmt, ...);

/* Number of errors reported so far. */
int error_count(void);

#endif
