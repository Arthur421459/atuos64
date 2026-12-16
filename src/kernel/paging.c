#include <kernel/heap.h>
#include <kernel/paging.h>
#include <stdint.h>
#include <lib/string.h>
void *phys_to_virt(void* addr) {
    uintptr_t virtual_addr = (uintptr_t)addr + (uintptr_t)directmap_start;
    return (void*)virtual_addr;
}

uint64_t get_cr3() {
    uint64_t result;
    asm volatile ("mov %%cr3, %0" : "=r"(result));
    return result;
}
void* get_cr3_usableaddr() {
    return phys_to_virt((void*)(get_cr3() & pgmask1));
}

// use this only in map page
void verify_full(uint64_t* addr, uint64_t mask) {
    if (*addr & full_pagedir) return;
    uint64_t* a = (uint64_t*)(*addr & pgmask);
    a = phys_to_virt(a);
    int counter = 1;
    for (int i = 0; i < 512; i++) {
        if (a[i] & mask) counter++;
    }
    if (counter >= 512) *addr |= full_pagedir; 
}

void verify_notfull(uint64_t* addr, uint64_t mask) {
    if (!(*addr & full_pagedir)) return;
    uint64_t* a = (uint64_t*)(*addr & pgmask);
    a = phys_to_virt(a);
    int counter = 0;
    for (int i = 0; i < 512; i++) {
        if (a[i] & mask) counter++;
    }
    if (counter < 512) *addr &= ~(full_pagedir); 
}

void set_invalid_pml(uint64_t* addr, uint64_t dflags, uint64_t mask) {
    if (!(*addr & 1)) {
        uint64_t pageaddr = ppalloc(1) << 12;
        memset(phys_to_virt((void*)pageaddr), 0, 4096);
        *addr = pageaddr | dflags;
    } else {
        if ((*addr & osattr_maskdir) != (dflags & osattr_maskdir)) *addr |= multiple_pagedir;
        *addr |= dflags & user_page;
        verify_full(addr, mask);
    }
}
void map_1page(uint64_t* pml4addr, uint64_t physpage, uint64_t virtpage, uint64_t tflags, uint64_t dflags) {
    uintptr_t pml4offset = (virtpage >> 27) & 0x1FF;
    uintptr_t pml3offset = (virtpage >> 18) & 0x1FF;
    uintptr_t pml2offset = (virtpage >> 9) & 0x1FF;
    uintptr_t pml1offset = virtpage & 0x1FF;

    tflags &= ~(pgmask);
    dflags &= ~(pgmask);

    set_invalid_pml(pml4addr+pml4offset, dflags, full_pagedir);

    uint64_t* pml3addr = (uint64_t*)(pml4addr[pml4offset] & pgmask);
    pml3addr = phys_to_virt(pml3addr);

    set_invalid_pml(pml3addr+pml3offset, dflags, full_pagedir);
    uint64_t* pml2addr = (uint64_t*)(pml3addr[pml3offset] & pgmask);
    pml2addr = phys_to_virt(pml2addr);

    set_invalid_pml(pml2addr+pml2offset, dflags, page_present);
    uint64_t* pml1addr = (uint64_t*)(pml2addr[pml2offset] & pgmask);
    pml1addr = phys_to_virt(pml1addr);

    pml1addr[pml1offset] = (physpage << 12) | tflags;
    invlpg((void*)(virtpage << 12));
}

void unmap_1page(uint64_t* pml4addr, uint64_t page) {
    uintptr_t pml4offset = (page >> 27) & 0x1FF;
    uintptr_t pml3offset = (page >> 18) & 0x1FF;
    uintptr_t pml2offset = (page >> 9) & 0x1FF;
    uintptr_t pml1offset = page & 0x1FF;

    if (!(pml4addr[pml4offset] & 1)) return;

    uint64_t* pml3addr = (uint64_t*)(pml4addr[pml4offset] & pgmask);
    pml3addr = phys_to_virt(pml3addr);

    if (!(pml3addr[pml3offset] & 1)) return;

    uint64_t* pml2addr = (uint64_t*)(pml3addr[pml3offset] & pgmask);
    pml2addr = phys_to_virt(pml2addr);

    if (!(pml2addr[pml2offset] & 1)) return;

    uint64_t* pml1addr = (uint64_t*)(pml2addr[pml2offset] & pgmask);
    pml1addr = phys_to_virt(pml1addr);

    pml1addr[pml1offset] = 0;

    verify_notfull(pml4addr+pml4offset, full_pagedir);
    verify_notfull(pml3addr+pml3offset, full_pagedir);
    verify_notfull(pml2addr+pml2offset, page_present);

    invlpg((void*)(page << 12));
}

void del1page(uint64_t* pml4addr, uint64_t page) { 
    uintptr_t pml4offset = (page >> 27) & 0x1FF;
    uintptr_t pml3offset = (page >> 18) & 0x1FF;
    uintptr_t pml2offset = (page >> 9) & 0x1FF;
    uintptr_t pml1offset = page & 0x1FF;

    if (!(pml4addr[pml4offset] & 1)) return;

    uint64_t* pml3addr = (uint64_t*)(pml4addr[pml4offset] & pgmask);
    pml3addr = phys_to_virt(pml3addr);

    if (!(pml3addr[pml3offset] & 1)) return;

    uint64_t* pml2addr = (uint64_t*)(pml3addr[pml3offset] & pgmask);
    pml2addr = phys_to_virt(pml2addr);

    if (!(pml2addr[pml2offset] & 1)) return;

    uint64_t* pml1addr = (uint64_t*)(pml2addr[pml2offset] & pgmask);
    pml1addr = phys_to_virt(pml1addr);
    mark_free(pml1addr[pml1offset] >> 12, 1);
}

void unmap_n_del1page(uint64_t* pml4addr, uint64_t page) {
    uintptr_t pml4offset = (page >> 27) & 0x1FF;
    uintptr_t pml3offset = (page >> 18) & 0x1FF;
    uintptr_t pml2offset = (page >> 9) & 0x1FF;
    uintptr_t pml1offset = page & 0x1FF;

    if (!(pml4addr[pml4offset] & 1)) return;

    uint64_t* pml3addr = (uint64_t*)(pml4addr[pml4offset] & pgmask);
    pml3addr = phys_to_virt(pml3addr);

    if (!(pml3addr[pml3offset] & 1)) return;

    uint64_t* pml2addr = (uint64_t*)(pml3addr[pml3offset] & pgmask);
    pml2addr = phys_to_virt(pml2addr);

    if (!(pml2addr[pml2offset] & 1)) return;

    uint64_t* pml1addr = (uint64_t*)(pml2addr[pml2offset] & pgmask);
    pml1addr = phys_to_virt(pml1addr);

    mark_free(pml1addr[pml1offset] >> 12, 1);
    pml1addr[pml1offset] = 0;

    verify_notfull(pml4addr+pml4offset, full_pagedir);
    verify_notfull(pml3addr+pml3offset, full_pagedir);
    verify_notfull(pml2addr+pml2offset, page_present);

    invlpg((void*)(page << 12));
}

void map_page(uint64_t *pml4addr, uint64_t physpage, uint64_t virtpage, uint64_t pages, uint64_t tflags, uint64_t dflags) {
    for (uint64_t i = 0; i < pages;i++) {
        map_1page(pml4addr, physpage+i, virtpage+i, tflags, dflags);
    }
}
void unmap_page(uint64_t *pml4addr, uint64_t first, uint64_t pages) {
    for (uint64_t i = 0; i < pages;i++) {
        unmap_1page(pml4addr, first+i);
    }
}
void delpage(uint64_t *pml4addr, uint64_t first, uint64_t pages) {
    for (uint64_t i = 0; i < pages;i++) {
        del1page(pml4addr, first+i);
    }
}
void unmap_n_delpage(uint64_t *pml4addr, uint64_t first, uint64_t pages) {
    for (uint64_t i = 0; i < pages;i++) {
        unmap_n_del1page(pml4addr, first+i);
    }
}

uintptr_t vpalloc(uint64_t pages) {
    if (pages == 0) return 0;
    uintptr_t* pml4 = get_cr3_usableaddr();
    uintptr_t counter = 0;
    uintptr_t pg = 0;
    
    for (int i = 1; i < 256; i++) {
        if (!counter) pg = (uintptr_t)i << 27;
        if (pml4[i] & full_pagedir) {counter = 0; pg = 0; continue;}
        if (!(pml4[i] & 1)) {
            counter += (1ULL << 27);
            if (counter >= pages) return pg;
            continue;
        }
        if (counter >= pages) return pg;

        uintptr_t* pml3 = phys_to_virt((void*)(pml4[i] & pgmask));
        for (int j = 0; j < 512; j++) {
            if (!counter) pg = ((uintptr_t)j << 18) + ((uintptr_t)i << 27);

            if (pml3[j] & full_pagedir) {counter = 0; pg = 0; continue;}
            if (!(pml3[j] & 1)) {
                counter += (1ULL << 18);
                if (counter >= pages) return pg;
                continue;
            }
            if (counter >= pages) return pg;

            uintptr_t* pml2 = phys_to_virt((void*)(pml3[j] & pgmask));

            for (int k = 0; k < 512; k++) {
                if(!counter) pg = ((uintptr_t)k << 9) + ((uintptr_t)j << 18) + ((uintptr_t)i << 27);

                if (pml2[k] & full_pagedir) {counter = 0; pg = 0; continue;}
                if (!(pml2[k] & 1)) {
                    counter += (1ULL << 9);
                    if (counter >= pages) return pg;
                    continue;
                }
                if (counter >= pages) return pg;

                uintptr_t* pml1 = phys_to_virt((void*)(pml2[k] & pgmask));

                for (int l = 0; l < 512; l++) {
                    if (pml1[l] & 1) {
                        pg = 0;
                        counter = 0;
                    } else {
                        if (!counter) {
                            pg = l + ((uintptr_t)k << 9) + ((uintptr_t)j << 18) + ((uintptr_t)i << 27);
                        }
                        counter++;
                    }
                    if (counter >= pages) return pg;
                }
            }
        }
    }
    if (counter < pages) return 0;
    return pg;
}


tuple palloc_virt_and_phys(uintptr_t pages, uint64_t tflags, uint64_t dflags) {
    uintptr_t physpage = ppalloc(pages);
    uintptr_t virtpage = vpalloc(pages);
    map_page(get_cr3_usableaddr(), physpage, virtpage, pages, tflags, dflags);
    tuple prog;
    prog.a = virtpage << 12;
    prog.b = physpage << 12;
    memset((void*)prog.a, 0, pages << 12);
    return prog;
}
tuple lpalloc_virt_and_phys(uintptr_t pages, uint64_t tflags, uint64_t dflags) {
    uintptr_t physpage = ppalloc(pages);
    uintptr_t virtpage = vpalloc(pages);
    map_page(get_cr3_usableaddr(), physpage, virtpage, pages, tflags, dflags);
    tuple prog;
    prog.a = virtpage << 12;
    prog.b = physpage << 12;
    memset((void*)prog.a, 0, pages << 12);
    return prog;
}
void *palloc(uintptr_t pages, uint64_t tflags, uint64_t dflags) {
    uintptr_t virtpage = vpalloc(pages);
    uintptr_t physpage = ppalloc(pages);
    map_page(get_cr3_usableaddr(), physpage, virtpage, pages, tflags, dflags);
    memset((void*)(virtpage << 12), 0, pages << 12);
    return (void*)(virtpage << 12);
}
void *lpalloc(uintptr_t pages, uint64_t tflags, uint64_t dflags) {
    uintptr_t virtpage = vpalloc(pages);
    uintptr_t physpage = ppalloc(pages);
    map_page(get_cr3_usableaddr(), physpage, virtpage, pages, tflags, dflags);
    memset((void*)(virtpage << 12), 0, pages << 12);
    return (void*)(virtpage << 12);
}