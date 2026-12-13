#include <kernel/gdt.h>
#include <kernel/idt.h>
#include <kernel/paging.h>
#include <kernel/heap.h>
#include <lib/tuple.h>
#include <kernel/elf.h>
#include <kernel/gs.h>
#include <kernel/scheduler.h>
#include <stdint.h>
#include <lib/string.h>

extern uint64_t pml4kpg[512];

void set_essential_paging(uintptr_t* pml4) {
    memcpy(pml4+256, pml4kpg+256, 2048); // set base
}

void set_kernel_stack(uintptr_t stack) {
    ktss.rsp0 = stack;
    cpuinfo.kernel_stack = stack;
}

struct load_progresult load_program(uint8_t* programptr) {
    struct load_progresult a = {0};
    if (!is_elf(programptr)) return a;
    if (!is_compatible(programptr)) return a;
    a.rsp = 0x7FFFFFFFF000;
    a.krsp = 0xffffffff70000000;

    uintptr_t* pml4 = (uintptr_t*)(ppalloc(1) << 12);
    a.cr3 = (uintptr_t)pml4;

    uintptr_t* mpml4 = phys_to_virt(pml4);
    memset(mpml4, 0, 4096);
    uintptr_t stack = ppalloc(512);
    uintptr_t kstack = ppalloc(512);
    //uint8_t* mstack = phys_to_virt(stack);
    set_essential_paging(mpml4);
    map_page(mpml4, stack, (0x7FFFFFFFF-512), 512, page_present | page_writable | user_page | progstack_pagetble, page_present | page_writable | user_page | progstack_pagedir);
    map_page(mpml4, kstack, 0xffffffff70000-512, 512, page_present | page_writable | kernel_pagetble, page_present | page_writable | kernel_pagedir);
    struct elf_header* elfh = (struct elf_header*)programptr;
    struct ph_entry* ph_entries = (struct ph_entry*)(programptr+elfh->pheader_ofs);

    a.rip = elfh->pentry_ofs;
    for (int i = 0; i < elfh->entrynum_ph; i++) {
        struct ph_entry entry = ph_entries[i];
        if (entry.seg_type != 1) continue;
        uint8_t* ph_ptr = (uint8_t*)amalloc(entry.p_memsz, page_present | page_writable | sysmisc_pagetble,
        page_present | page_writable | sysmisc_pagedir);
        struct malloc_header* hd = (struct malloc_header*)(ph_ptr-sizeof(struct malloc_header));
        memcpy(ph_ptr, programptr+entry.p_offset, entry.p_filesz);
        map_page(mpml4, hd->phys_page, entry.p_vaddr >> 12, (entry.p_memsz+4095) >> 12,
        page_present | page_writable | user_page | prog_pagetble,
        page_present | page_writable | user_page | prog_pagedir);
    }

    return a;
}