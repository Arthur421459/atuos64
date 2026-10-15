#include <atuos/time.h>
#include <atuos/syscall.h>
void sleep(uint32_t sec) {
    atuos_syscall(sec, 0,0,0,0,0, 2);
}
void msleep(uint32_t msec) {
    atuos_syscall(msec, 0,0,0,0,0, 0x82);
}