#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { int quot, rem; } div_t; typedef struct { long quot, rem; } ldiv_t; typedef struct { long long quot, rem; } lldiv_t;
void *malloc(size_t), *calloc(size_t, size_t), *realloc(void*, size_t), *aligned_alloc(size_t, size_t); int posix_memalign(void**, size_t, size_t); void free(void*); __attribute__((noreturn)) void abort(void); __attribute__((noreturn)) void exit(int); int atexit(void (*)(void));
int abs(int), atoi(const char*), rand(void), system(const char*); void srand(unsigned); long labs(long), atol(const char*); long long llabs(long long), atoll(const char*); double atof(const char*), strtod(const char*, char**); float strtof(const char*, char**); long double strtold(const char*, char**); long strtol(const char*, char**, int); long long strtoll(const char*, char**, int); unsigned long strtoul(const char*, char**, int); unsigned long long strtoull(const char*, char**, int); div_t div(int, int); ldiv_t ldiv(long, long); lldiv_t lldiv(long long, long long); char* getenv(const char*); void* bsearch(const void*, const void*, size_t, size_t, int (*)(const void*, const void*)); void qsort(void*, size_t, size_t, int (*)(const void*, const void*)); void _Exit(int) __attribute__((noreturn)); void quick_exit(int) __attribute__((noreturn)); int at_quick_exit(void (*)(void));
#ifdef __cplusplus
}
#endif
#define RAND_MAX 32767
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
