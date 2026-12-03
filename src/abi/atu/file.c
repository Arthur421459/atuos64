#include <atuos/file.h>
#include <atuos/syscall.h>
#include <stddef.h>
uint64_t find_file(const char* name, uint32_t root, struct file* f) {
    return atuos_syscall((size_t)f, (size_t)name, root, 0, 0, 0, 10);
}
uint64_t read_filedata(struct file *file1, uint8_t *buffer) {
    return atuos_syscall((size_t)buffer, (size_t)file1, 0, 0, 0, 0, 11);
}
