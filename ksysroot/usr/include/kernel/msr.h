#ifndef MSR_H
#define MSR_H
#include <stdint.h>
#include <stdbool.h>
#include "kernel/cpuid.h"
// msr
#define IA32_APIC_BASE_MSR 0x1B
#define IA32_APIC_BASE_MSR_BSP 0x100 // Processor is a BSP
#define IA32_APIC_BASE_MSR_ENABLE 0x800


#define GS_BASE 0xC0000101
#define KERNEL_GS_BASE 0xC0000102

#define STAR 0xC0000081
#define LSTAR 0xC0000082
#define SFMASK 0xC0000084

static inline uint64_t rdmsr(uint32_t msr)
{
    uint32_t lo;
    uint32_t hi;

    asm volatile (
        "rdmsr"
        : "=a"(lo), "=d"(hi)
        : "c"(msr)
    );

    return ((uint64_t)hi << 32) | lo;
}

static inline void wrmsr(uint32_t msr, uint64_t value)
{
    uint32_t lo = (uint32_t)value;
    uint32_t hi = (uint32_t)(value >> 32);

    asm volatile (
        "wrmsr"
        :
        : "c"(msr), "a"(lo), "d"(hi)
        : "memory"
    );
}
static inline bool has_msr() {
    struct cpuid_result r = cpuid(1, 0);
    return (r.edx & CPUID_EDX_MSR) != 0;
}
#endif