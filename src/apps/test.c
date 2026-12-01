#include <atuos/core.h>
#include <atuos/time.h>
#include <atuos/syscall.h>
#include <stdint.h>
char a[] = "Test.......";
char b[] = "-";
char c[] = "|";

void main() {
    print_wpos("Hello world!", 0);
    print_wpos("From a syscall :D", 80);
    print_wpos(a, 240);
    bool a = false;
    while (true) {
        if (a) {
            print_wpos(b, 320);
        } else {
            print_wpos(c, 320);
        }
        a = !a;
        msleep(500);
    }
}
