#include <kernel/cpuid.h>
#include <kernel/apic.h>
#include <kernel/gs.h>
#include <kernel/msr.h>
#include <stdint.h>
struct cpu_info cpuinfo;
extern uintptr_t stack_top;
void init_gs() {
    cpuinfo.apic_id = get_apicid();
    cpuinfo.kernel_stack = stack_top;
    wrmsr(GS_BASE, (uint64_t)&cpuinfo);
    wrmsr(KERNEL_GS_BASE, (uint64_t)&cpuinfo);
    
    // enable FSGSBASE
    struct cpuid_result a = cpuid(7, 0);
    if (a.ebx & 1) {
        // FSGSBASE suported!
        enable_fsgsbase();
    }
}