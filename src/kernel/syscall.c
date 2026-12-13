#include "kernel/apic.h"
#include "lib/string.h"
#include <kernel/msr.h>
#include <kernel/syscall.h>
#include <kernel/kernel.h>
#include <kernel/heap.h>
#include <kernel/paging.h>
#include <kernel/atufs.h>
#include <drivers/ata.h>
#include <lib/string.h>
#include <stdint.h>

extern void sys_call();
extern void enable_syscall();

char nnumstr[20];
uintptr_t syscall_handler(uintptr_t rdi, uintptr_t rsi, uintptr_t rdx, uintptr_t r10, uintptr_t r8, uintptr_t r9, uintptr_t rax) {
    uintptr_t ret = 0;
    switch (rax) {
        case 0:
            snum_to_str(rdi, nnumstr);
            print_wpos("Program return code:", 0x07, 160);
            print_wpos(nnumstr, 0x07, 182);
            while(1);
            break;
        case 1:
            print_wpos((const char*)rdi, 0x07, rsi);
            break;
        case 2:
            sleep(rdi);
            break;
        case 0x82:
            msleep(rdi);
            break;
        case 4:
            ret = (uintptr_t)malloc(rdi, page_present | page_writable | user_page | progalloc_pagetble, page_present | page_writable | user_page | progalloc_pagedir);
            break;
        case 5:
            free((void*)rdi);
            break;
        case 10: {
            // rdi filebuffer, rdx root, rsi name  =eax filenum
            uint64_t size;
            struct file* rootbuffer = kmalloc(sizeof(struct file));
            read_sector_part(atufsinfo.file0+rdx, (uint16_t*)rootbuffer, 1);
            uint16_t* buffer = kmalloc(rootbuffer->size);
            size = read_filedata(rootbuffer, (uint8_t*)buffer);
            ret = find_file((void*)rsi, (uint8_t*)buffer, size, (void*)rdi);
            free(rootbuffer);
            free(buffer);
            break;
        }
        case 11: {
            // =rax size     rsi filebuffer rdi buffer
            uint64_t size;
            size = read_filedata((struct file*)rsi, (void*)rdi);
            ret = size;
            break;
        }

    }
    return ret;
}
void init_syscall() {
    wrmsr(LSTAR, (uint64_t)&sys_call);
    wrmsr(STAR, 0x0013000800000000);
    wrmsr(SFMASK, 0x600);
    enable_syscall();
}