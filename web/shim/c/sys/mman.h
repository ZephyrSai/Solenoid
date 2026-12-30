#pragma once
#include <stddef.h>
#include <stdlib.h>
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_PRIVATE 2
#define MAP_ANON 32
#define MAP_FAILED ((void*)-1)
inline void* mmap(void*, size_t n, int, int, int, long) { void* p = malloc(n); return p ? p : MAP_FAILED; }
inline int munmap(void* p, size_t) { free(p); return 0; }
