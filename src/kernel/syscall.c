#include <kernel/msr.h>
#include <kernel/syscall.h>
#include <kernel/kernel.h>
#include <stdint.h>
extern void sys_call();
extern void enable_syscall();
uintptr_t syscall_handler(uintptr_t rdi, uintptr_t rsi, uintptr_t rdx, uintptr_t r10, uintptr_t r8, uintptr_t r9, uintptr_t rax) {
    uintptr_t rrax = 0;
    switch (rax) {
        case 1:
            print_wpos((const char*)rdi, 0x07, rsi);
            break;
    }
    return rrax;
}
void init_syscall() {
    wrmsr(LSTAR, (uint64_t)&sys_call);
    enable_syscall();
}