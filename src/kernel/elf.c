#include <kernel/elf.h>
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
    if (elfh->arch != 0x3E) {return false;} // check arch (correct is x86_64)
    return true;
}