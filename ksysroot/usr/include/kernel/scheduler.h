#ifndef SCHEDULER_H
#define SCHEDULER_H
#include <stdint.h>
struct load_progresult {
    uintptr_t cr3;
    uintptr_t rsp;
    uintptr_t rip;
    uintptr_t krsp;
};
struct load_progresult load_program(uint8_t* programptr);
void set_kernel_stack(uintptr_t stack);
#endif