#ifndef GSS_H
#define GSS_H
#include <stdint.h>
struct cpu_info {
    uint32_t thread_id;
    uint32_t pid;
    uint64_t apic_id;
    uint64_t user_stack;
    uint64_t kernel_stack;
} __attribute__((packed));
extern struct cpu_info cpuinfo;

void init_gs();
void enable_fsgsbase();
#endif