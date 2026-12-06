/* GOS freestanding shim */
#pragma once
#include <stddef.h>
void *malloc(size_t); void *calloc(size_t, size_t); void *realloc(void *, size_t); void free(void *);
int atoi(const char *); long strtol(const char *, char **, int); double strtod(const char *, char **);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
static inline int abs(int x) { return x < 0 ? -x : x; }
