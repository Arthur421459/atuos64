#ifndef APIC_H
#define APIC_H
#include <stdint.h>
#include <stdbool.h>
#include <drivers/cmos.h>

#define MasterPIC_code 0x20
#define SlavePIC_code 0xA0
#define MasterPIC_data 0x21
#define SlavePIC_data 0xA1

#define initialpic_freq 1193182

extern volatile uint32_t* lapic;
extern volatile uint32_t sectick;
extern volatile uintptr_t tick;
extern volatile uint32_t systime;
extern volatile nixt worldtime;

struct irq_stack {
    uintptr_t r15;
    uintptr_t r14;
    uintptr_t r13;
    uintptr_t r12;
    uintptr_t r11;
    uintptr_t r10;
    uintptr_t r9;
    uintptr_t r8;

    void* rdi;
    void* rsi;

    uintptr_t rdx;
    uintptr_t rcx;
    uintptr_t rbx;
    uintptr_t rax;

    uintptr_t num;

    void* rip;
    uint16_t cs;

    uintptr_t rflags;
    void* rsp;
    uint16_t ss;
} __attribute__((aligned));

#define osfreq 250
#define tickinms (1000 / osfreq)

void remap_oldpic(uint8_t master_ofs, uint8_t slave_ofs);
void disable_oldpic();

void sleep(uint64_t sec);
void msleep(uint64_t msec);

void set_pit_freq(uint32_t freq);
void init_time();

bool has_apic();
void set_apic();
uint8_t get_apicid();
#endif