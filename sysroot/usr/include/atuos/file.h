#ifndef FILE_H
#define FILE_H
#include <atuos/core.h>
struct extent {
    uint64_t startcluster;
    uint64_t manyclusters;
} __attribute__((packed));

struct file {
    uint64_t size;
    uint64_t last_mod;
    uint64_t last_access;
    uint64_t creation;
    uint16_t user_id;
    uint8_t attributes;
    uint8_t future;
    uint32_t padding;
    union {
        uint8_t data[472];
        struct extent extents[29];
    } __attribute__((packed));
} __attribute__((packed));
struct entry {
    uint64_t file;
    uint16_t entry_size;
    uint16_t atr;
    uint16_t namesize;
    uint16_t padding;
    uint8_t name[];
} __attribute__((packed));

uint64_t read_filedata(struct file* file1, uint8_t* buffer);
uint64_t find_file(const char* name, uint32_t root, struct file* f);

#endif