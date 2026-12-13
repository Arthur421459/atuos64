#include <atuos/file.h>
#include <atuos/core.h>
#include <atuos/time.h>
#include <atuos/syscall.h>
#include <stdint.h>
#include <string.h>
char a[] = "Test.......";
char b[] = "-";
char c[] = "|";

int main() {
    struct file* framesfile = malloc(sizeof(struct file));
    find_file("frames.txt", 0, framesfile);
    uint8_t* framesraw = malloc(framesfile->size+1);
    void* fraw = framesraw;
    read_filedata(framesfile, framesraw);
    free(framesfile);
    char* framebuffer = malloc(2000);
    while (*framesraw != 0) {
        memcpy(framebuffer, framesraw, 2000);
        print_text(framebuffer, 0);
        framesraw += 2000;
        msleep(32);
    }
    free(fraw);
    free(framebuffer);
    return 0;
}
