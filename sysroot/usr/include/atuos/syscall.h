#ifndef _SYSCALL_H
#define _SYSCALL_H
#include <stddef.h>
#include <stdint.h>

uintptr_t atuos_syscall(size_t rdi, size_t rsi, size_t rdx, size_t r10, size_t r8, size_t r9, size_t funcnum);
void atuos_syscall_noret(size_t rdi, size_t rsi, size_t rdx, size_t r10, size_t r8, size_t r9, size_t funcnum) __attribute__((__noreturn__));
#endif