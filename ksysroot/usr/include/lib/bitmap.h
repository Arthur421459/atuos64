#ifndef BITMAP_H
#define BITMAP_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "lib/tuple.h"
void mark_true(void* bitmaptr, uint64_t first, uint64_t size);
void mark_false(void* bitmaptr, uint64_t first, uint64_t size);

uint64_t bmp_alloc(void *bitmaptr, uint64_t size, uint64_t bitmapsize);
tuple webmp_alloc(void *bitmaptr, uint64_t size, uint64_t bitmapsize);
#endif