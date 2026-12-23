#pragma once

// Everything that programs want from here is in stdlib.h; old books include this one.
#include <stddef.h>
#include <stdio.h>

void *malloc(size_t size);
void *calloc(size_t count, size_t size);
void *realloc(void *p, size_t size);
void free(void *p);
void *aligned_alloc(size_t align, size_t size);
void *memalign(size_t align, size_t size);
size_t malloc_usable_size(void *p);  // As with glibc: 24, 40, 56 ...
