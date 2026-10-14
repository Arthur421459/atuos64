#include "lib/bitmap.h"
#include <stdint.h>
#include <stdbool.h>
void mark_true(void *bitmaptr, uint64_t first, uint64_t size) {
    uint8_t* ptr = (uint8_t*)bitmaptr;
    for (uint64_t i = first; i < (first+size);i++) {
        uint64_t byte = i >> 3;
        uint64_t localb = i & 7;
        ptr[byte] |= 1 << localb;
    }
}

void mark_false(void *bitmaptr, uint64_t first, uint64_t size) {
    uint8_t* ptr = (uint8_t*)bitmaptr;
    for (uint64_t i = first; i < (first+size);i++) {
        uint64_t byte = i >> 3;
        uint64_t localb = i & 7;

        ptr[byte] &= ~(1 << localb);
    }
}

uint64_t bmp_alloc(void *bitmaptr, uint64_t size, uint64_t bitmapsize) {
    uint8_t* ptr = (uint8_t*)bitmaptr; 
    uintptr_t result = 0;
    uintptr_t counter = 0;
    for (uintptr_t i = 0;i < bitmapsize;i++) {
        if (counter >= size) break;
        uint64_t byte = i >> 3;
        uint64_t localb = i & 7;
        if (!(ptr[byte] & (1 << localb))) {
            if (!counter) {
                result = i;
            }
            counter++;
        } else {
            counter = 0;
        }
    }
    if (counter != size) return UINTPTR_MAX;
    mark_true(bitmaptr, result, size);
    return result;
}

tuple webmp_alloc(void *bitmaptr, uint64_t size, uint64_t bitmapsize) {
    uint8_t* ptr = (uint8_t*)bitmaptr; 
    tuple result = {0};
    bool a = false;
    uintptr_t counter = 0;
    for (uintptr_t i = 0;i < bitmapsize;i++) {
        if (counter >= size) break;
        uint64_t byte = i >> 3;
        uint64_t localb = i & 7;
        if (!(ptr[byte] & (1 << localb))) {
            if (!a) {
                result.a = i;
                a = true;
            }
            counter++;
        } else if (!a) {
            continue;
        } else break;
    }
    result.b = counter;
    mark_true(bitmaptr, result.a, result.b);
    return result;
}