#include <atuos/core.h>
#include <atuos/syscall.h>
#include <stdint.h>
void *malloc(size_t bytes) {
    return (void*)atuos_syscall(bytes, 0,0,0,0,0, 4);
}
void print_wpos(const char* str, int pos) {
    atuos_syscall((uintptr_t)str, (uintptr_t)pos, 0,0,0,0, 1);
}
void free(void* ptr) {
    atuos_syscall((uintptr_t)ptr, 0, 0, 0, 0, 0, 5);
}
void wait_irq(uint8_t irq) {
    atuos_syscall((uintptr_t)irq, 0,0,0,0,0, 3);
}