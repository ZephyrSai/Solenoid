#pragma once
#include <stdarg.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct File FILE; typedef long fpos_t; extern FILE *stdin, *stdout, *stderr; int snprintf(char*, size_t, const char*, ...) __attribute__((format(printf, 3, 4))), vsnprintf(char*, size_t, const char*, va_list), sscanf(const char*, const char*, ...), printf(const char*, ...), fprintf(FILE*, const char*, ...), vfprintf(FILE*, const char*, va_list), vprintf(const char*, va_list), sprintf(char*, const char*, ...), vsprintf(char*, const char*, va_list), fflush(FILE*), fclose(FILE*), remove(const char*), rename(const char*, const char*), fputc(int, FILE*), fputs(const char*, FILE*), puts(const char*), putchar(int);
FILE* fopen(const char*, const char*); size_t fread(void*, size_t, size_t, FILE*), fwrite(const void*, size_t, size_t, FILE*);
#ifdef __cplusplus
}
#endif
#define EOF (-1)
#define BUFSIZ 1024
