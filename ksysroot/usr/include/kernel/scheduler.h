#ifndef SCHEDULER_H
#define SCHEDULER_H
#include <stdint.h>
struct load_progresult {
    uintptr_t cr3;
    uintptr_t rsp;
    uintptr_t rip;
};
struct load_progresult load_program(uint8_t* programptr);
#endif