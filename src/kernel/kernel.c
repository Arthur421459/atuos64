#include "kernel/scheduler.h"
#include <drivers/ata.h>
#include <kernel/atufs.h>
#include <kernel/heap.h>
#include <kernel/idt.h>
#include <kernel/io.h>
#include <kernel/scheduler.h>
#include <stdint.h>
extern volatile char* tvideo;
extern uintptr_t stack_top;

extern void print(const char* str, uint8_t color);

void set_cursor_pos(uint16_t pos) {
    outb(0x3d4, 0x0F); // set reg
    outb(0x3d5, (uint8_t) pos & 0xff); // change reg
    outb(0x3d4, 0x0e);
    outb(0x3d5, (uint8_t) ((pos >> 8) & 0xFF));
}
void clear() {
    for (int i = 0; i < 4000; i++) {
        if (i & 1) {
            tvideo[i] = 0x07;
        } else {
            tvideo[i] = 0;
        }
    }
}

int set_cursor_pos_xy(int x, int y) {
    int abspos = y * 80 + x;
    set_cursor_pos(abspos);
    return abspos;
}
void printchar_wpos(char c, int color, int pos) {
    if (pos >= 4000) {
        return;
    }
    pos *= 2;
    tvideo[pos++] = c;
    tvideo[pos++] = color;
}
void printchar_wposxy(char c, int color, int x, int y) {
    printchar_wpos(c, color, (80*y)+x);
}

void print_wpos(const char* str, int color, int pos) {
    while (*str) {
        printchar_wpos(*str++, color, pos++);
    }
}
void print_wposxy(const char* str, int color, int x, int y) {
    print_wpos(str, color, (80*y)+x);
}
extern void start_program(uintptr_t cr3, uintptr_t rsp, uintptr_t rip, uintptr_t krsp);
void kernel_main() {
    tvideo = (volatile char*)0xFFFF8000000B8000;

    struct file* filebuffer = kmalloc(512);
    read_sector_part(atufsinfo.file0, (uint16_t*)filebuffer, 1);

    uint8_t* buffer = kmalloc(filebuffer->size);
    read_filedata(filebuffer, buffer);

    find_file("badapple", buffer, filebuffer->size, filebuffer);

    free(buffer);

    buffer = kmalloc(filebuffer->size);
    read_filedata(filebuffer, buffer);
    
    struct load_progresult prog = load_program(buffer);

    free(buffer);
    free(filebuffer);

    set_kernel_stack(prog.krsp);
    start_program(prog.cr3, prog.rsp, prog.rip, prog.krsp);
    //print("Hello World!", 0x07);
}