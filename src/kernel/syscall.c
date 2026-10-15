#include <kernel/msr.h>
#include <kernel/syscall.h>
#include <kernel/kernel.h>
#include <kernel/heap.h>
#include <kernel/paging.h>
#include <stdint.h>

extern void sys_call();
extern void enable_syscall();
uintptr_t syscall_handler(uintptr_t rdi, uintptr_t rsi, uintptr_t rdx, uintptr_t r10, uintptr_t r8, uintptr_t r9, uintptr_t rax) {
    uintptr_t rrax = 0;
    switch (rax) {
        case 1:
            print_wpos((const char*)rdi, 0x07, rsi);
            break;
        case 2:
            //sleep(rdi);
        case 4:
            rrax = (uintptr_t)malloc(rdi, page_present | page_writable | user_page | progalloc_pagetble, page_present | page_writable | user_page | progalloc_pagedir);
            break;
        case 5:
            free((void*)rdi);
            break;
    }
    return rrax;
}
void init_syscall() {
    wrmsr(LSTAR, (uint64_t)&sys_call);
    enable_syscall();
}