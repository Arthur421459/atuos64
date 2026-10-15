#include <kernel/heap.h>
#include <lib/string.h>
#include <kernel/bootinfo.h>
#include <lib/bitmap.h>
#include <kernel/paging.h>
#include <stdint.h>



extern char ldheap_start[];
extern uint8_t* heap_start;
extern uint64_t heap_size;
extern uint64_t heap_sizepg;
extern uint64_t kernel_size;
extern uint64_t kernel_sizepg;
void mark_used(uint64_t first_page, uint64_t total) {
    for (uint64_t i = first_page; i < (first_page+total) && i < traminpages;i++) {
        uint64_t byte = i >> 3;
        uint64_t localb = i & 7;
        heap_start[byte] |= (1 << localb);
    }
}
void mark_free(uint64_t first_page, uint64_t total) {
    for (uint64_t i = first_page; i < (first_page+total) && i < traminpages;i++) {
        uint64_t byte = i >> 3;
        uint64_t localb = i & 7;
        heap_start[byte] &= ~(1 << localb);
    }
}
uintptr_t ppalloc(uint64_t pages) {
    uint64_t pagenum = bmp_alloc(heap_start, pages, heap_size);
    if (pagenum == 0) return 0;
    mark_used(pagenum, pages);
    return pagenum;
}
tuple we_ppalloc(uint64_t pages) {
    tuple result = {0};
    result = webmp_alloc(heap_start, pages, heap_size);
    if (result.b == 0) return result;
    mark_used(result.a, pages);
    
    return result;
}


void init_heap(struct smap* smaps, int total_smaps) {

    memset(heap_start, 0xFF, heap_size);
    for (int i = 0; i < total_smaps;i++) {
        if (smaps[i].type == 1) {
            mark_free(smaps[i].base_addr >> 12,
            (smaps[i].length + 4095) >> 12);
        }
    }
    mark_used(0,0x100);
    mark_used(0x100,kernel_sizepg+heap_sizepg);
}

void *malloc(size_t bytes, uint64_t tflags, uint64_t dflags) {
    uint64_t total_pages = (bytes+sizeof(struct malloc_header)+4095) >> 12;
    tuple prog = palloc_virt_and_phys(total_pages, tflags, dflags);
    uint8_t* ptr = (uint8_t*)prog.a;
    struct malloc_header* header = (struct malloc_header*)ptr;
    header->total_bytes = bytes+sizeof(struct malloc_header);
    header->total_pages = total_pages;
    header->phys_page = prog.b >> 12;
    header->virt_page = prog.a >> 12;
    ptr += sizeof(struct malloc_header);
    return (void*)ptr;
}

void *amalloc(size_t bytes, uint64_t tflags, uint64_t dflags) {
    tuple prog = palloc_virt_and_phys((bytes+8191) >> 12, tflags, dflags);
    uint8_t* ptr = (void*)prog.a;
    ptr += 4096-sizeof(struct malloc_header);
    struct malloc_header* header = (struct malloc_header*)ptr;
    header->total_bytes = bytes+sizeof(struct malloc_header);
    header->total_pages = (bytes+sizeof(struct malloc_header)+4095) >> 12;
    header->phys_page = (prog.b >> 12) + 1;
    header->virt_page = (prog.a >> 12) + 1;
    ptr += sizeof(struct malloc_header);
    return (void*)ptr;
}

void *lmalloc(size_t bytes, uint64_t tflags, uint64_t dflags) {
    uint64_t total_pages = (bytes+sizeof(struct malloc_header)+4095) >> 12;
    tuple prog = lpalloc_virt_and_phys(total_pages, tflags, dflags);
    uint8_t* ptr = (uint8_t*)prog.a;
    struct malloc_header* header = (struct malloc_header*)ptr;
    header->total_bytes = bytes+sizeof(struct malloc_header);
    header->total_pages = total_pages;
    header->phys_page = prog.b >> 12;
    header->virt_page = prog.a >> 12;
    ptr += sizeof(struct malloc_header);
    return (void*)ptr;
}

void *lamalloc(size_t bytes, uint64_t tflags, uint64_t dflags) {
    tuple prog = lpalloc_virt_and_phys((bytes+8191) >> 12, tflags, dflags);
    uint8_t* ptr = (void*)prog.a;
    ptr += 4096-sizeof(struct malloc_header);
    struct malloc_header* header = (struct malloc_header*)ptr;
    header->total_bytes = bytes+sizeof(struct malloc_header);
    header->total_pages = (bytes+sizeof(struct malloc_header)+4095) >> 12;
    header->phys_page = (prog.b >> 12) + 1;
    header->virt_page = (prog.a >> 12) + 1;
    ptr += sizeof(struct malloc_header);
    return (void*)ptr;
}
void free(void* ptr) {
    uint8_t* cptr = ptr;
    struct malloc_header* header = (struct malloc_header*)(cptr-sizeof(struct malloc_header));
    uint64_t pgnumphys = header->phys_page;
    uint64_t pgnumvirt = header->virt_page;
    uintptr_t totalpages = header->total_pages;
    memset(header, 0, header->total_bytes);
    mark_free(pgnumphys, totalpages);
    unmap_page(get_cr3_usableaddr(), pgnumvirt, totalpages);
}
void *kmalloc(size_t bytes) {
    return malloc(bytes, page_present | page_writable, page_present | page_writable);
}
void *kamalloc(size_t bytes) {
    return amalloc(bytes, page_present | page_writable, page_present | page_writable);
}

void *klmalloc(size_t bytes) {
    return lmalloc(bytes, page_present | page_writable, page_present | page_writable);
}
void *klamalloc(size_t bytes) {
    return lamalloc(bytes, page_present | page_writable, page_present | page_writable);
}