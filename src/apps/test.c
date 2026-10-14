#include <atuos/core.h>
#include <atuos/time.h>
#include <atuos/syscall.h>
#include <stdint.h>
char a[] = "Test.......";
char b[] = "-";
char c[] = "|";

void main() {
    atuos_syscall((uintptr_t)"Hello world!", 0, 0, 0, 0, 0, 1);
    atuos_syscall((uintptr_t)"From a syscall :D", 80, 0, 0, 0, 0, 1);
    while(1);
    print_wpos(a, 0);
    bool a = false;
    while (true) {
        if (a) {
            print_wpos(b, 80);
        } else {
            print_wpos(c, 80);
        }
        a = !a;
        msleep(500);
    }
}
