
#include <kernel/elf.h>
#include <lib/tuple.h>
#include <stdint.h>
#include <stdbool.h>
#include <lib/string.h>
bool is_elf(uint8_t* buffer) {
    struct elf_header* elfh = (struct elf_header*)buffer;
    if (elfh->magic != 0x7F) {return false;} // check magic code
    if (!(cmpstr("ELF", (char*)elfh->elf_ascii))) {return false;} // check signature
    return true;
}
bool is_compatible(uint8_t* buffer) {
    if (!(is_elf(buffer))) {return false;}
    struct elf_header* elfh = (struct elf_header*)buffer;
    if (elfh->bits != 2) {return false;} // check 64 bits
    if (elfh->endian != 1) {return false;} // check endian (correct is little endian)
    if (elfh->elfh_ver != 1) {return false;} // check header ver
    if (elfh->elf_ver != 1) {return false;} // check elf ver
    if (elfh->arch != 0x3E && elfh->arch != 0x03) {return false;} // check arch (correct is x86_64 or x86)
    return true;
}
tuple load_entry(uint8_t* elfbuffer, uint8_t* buffer, uint32_t entrynum) {
    tuple tup = {0};
    if (!(is_compatible(elfbuffer))) return tup;
    struct elf_header* elfh = (struct elf_header*)elfbuffer;
    struct ph_entry* ph_entries = (struct ph_entry*)(elfbuffer+elfh->pheader_ofs);
    struct ph_entry entry = ph_entries[entrynum];
    if (entry.seg_type != 1) return tup;
    memcpy(buffer, elfbuffer+entry.p_offset, entry.p_filesz);
    memset((void*)((uintptr_t)(entry.p_vaddr+entry.p_filesz)), 0, (uintptr_t)(entry.p_memsz - entry.p_filesz));
    tup.a = entry.p_memsz;
    tup.b = entry.p_vaddr;
    return tup;
}
