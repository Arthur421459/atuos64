#include <kernel/idt.h>
#include <lib/string.h>
#include <kernel/gdt.h>
#include <kernel/kernel.h>
#include <stdint.h>
struct idt_entry idt[256];
struct idt_ptr itr;

void set_interrupt_idt(int i, uintptr_t offset, uint8_t attributes, uint16_t selector, uint8_t istoffset) {
    idt[i].low_offset = offset & 0xFFFF;
    idt[i].middle_offset = (offset >> 16) & 0xFFFF;
    idt[i].high_offset = (offset >> 32);
    idt[i].istoffset = istoffset & 0xFFFFFFFF;
    idt[i].attributes = attributes;
    idt[i].selector = selector;

    idt[i].reserved = 0; // nunca se sabe ne?
}

char *idtmensagens[] = {"Voce ja estudou matematica na escola?", "Verifique se voce quebrou o sistema", "/kill cpu",
"Verifique se voce quebrou o sistema parte 2", "Temos apenas 64 bits... E VOCE QUER MAIS", "Num deixo nao", "Que computador ruim e esse?",
"Eu odeio numeros fracionarios", 0, 0, "Meus parabens! voce fez uma tss invalida! :DDDD",
"Wow! um segmento invalido!", "Wow! um segmento invalido          na pilha!", "Voce nao tem poder aqui", "Nunca confie em ponteiros...", 0,
"Voce ja estudou fracao na escola?", "Aprenda a contar com um computador", "O cara se superou", "Voce ja estudou fracao na escola?",
"tome cuidado com maquinas virtuais...", "ret ou iret fracassado com sucesso!"};



extern void print_wpos(const char* str, int color, int pos);

char numstr[3];
char hexstr[19];
extern uintptr_t stack_top;
void int_handler(struct int_stack* stack) {
    clear();
    print_wpos("Kernel Panic!", 0x07, 0);
    print_wpos("Int num", 0x07, 80);
    print_wpos("Err code", 0x07, 160);
    print_wpos("cr2", 0x07, 240);
    print_wpos("RIP", 0x07, 320);
    print_wpos("Uma mensagem do kernel", 0x07, 480);
    print_wpos(idtmensagens[stack->num], 0x07, 560);

    num_to_str(stack->num, numstr);
    print_wpos(numstr, 0x07, 88);

    hex_to_str(stack->err, hexstr);
    print_wpos(hexstr, 0x07, 169);

    uintptr_t cr2value;
    asm volatile ("mov %%cr2, %0" : "=r"(cr2value));

    hex_to_str(cr2value, hexstr);
    print_wpos(hexstr, 0x07, 244);

    hex_to_str((uintptr_t)stack->rip, hexstr);
    print_wpos(hexstr, 0x07, 324);
    asm volatile("cli; hlt");
    ktss.rsp0 = stack_top;
}

void config_idt() {
    itr.base = (uintptr_t)idt;
    itr.limit = sizeof(idt) - 1;
    for (int i = 0; i < 256; i++) {
        switch (i) {
            // exceptions
            case 0:
                set_interrupt_idt(i, (uintptr_t)&int0,  0b10001110, 0x08, 0);
                break;
            case 1:
                set_interrupt_idt(i, (uintptr_t)&int1,  0b10001111, 0x08, 0);
                break;
            case 2:
                set_interrupt_idt(i, (uintptr_t)&int2,  0b10001110, 0x08, 0);
                break;
            case 3:
                set_interrupt_idt(i, (uintptr_t)&int3,  0b10001111, 0x08, 0);
                break;
            case 4:
                set_interrupt_idt(i, (uintptr_t)&int4,  0b10001111, 0x08, 0);
                break;
            case 5:
                set_interrupt_idt(i, (uintptr_t)&int5,  0b10001110, 0x08, 0);
                break;
            case 6:
                set_interrupt_idt(i, (uintptr_t)&int6,  0b10001110, 0x08, 0);
                break;
            case 7:
                set_interrupt_idt(i, (uintptr_t)&int7,  0b10001110, 0x08, 0);
                break;
            case 8:
                set_interrupt_idt(i, (uintptr_t)&int8,  0b10001110, 0x08, 0);
                break;
            case 10:
                set_interrupt_idt(i, (uintptr_t)&int10, 0b10001110, 0x08, 0);
                break;
            case 11:
                set_interrupt_idt(i, (uintptr_t)&int11, 0b10001110, 0x08, 0);
                break;
            case 12:
                set_interrupt_idt(i, (uintptr_t)&int12, 0b10001110, 0x08, 0);
                break;
            case 13:
                set_interrupt_idt(i, (uintptr_t)&int13, 0b10001110, 0x08, 0);
                break;
            case 14:
                set_interrupt_idt(i, (uintptr_t)&int14, 0b10001110, 0x08, 0);
                break;
            case 16:
                set_interrupt_idt(i, (uintptr_t)&int16, 0b10001110, 0x08, 0);
                break;
            case 17:
                set_interrupt_idt(i, (uintptr_t)&int17, 0b10001110, 0x08, 0);
                break;
            case 18:
                set_interrupt_idt(i, (uintptr_t)&int18, 0b10001110, 0x08, 0);
                break;
            case 19:
                set_interrupt_idt(i, (uintptr_t)&int19, 0b10001110, 0x08, 0);
                break;
            case 20:
                set_interrupt_idt(i, (uintptr_t)&int20, 0b10001110, 0x08, 0);
                break;
            case 21:
                set_interrupt_idt(i, (uintptr_t)&int21, 0b10001110, 0x08, 0);
                break;
            
            // irqs
            case 32:
                set_interrupt_idt(i, (uintptr_t)&irq0,  0b10001110, 0x08, 0);
                break;
            case 33:
                set_interrupt_idt(i, (uintptr_t)&irq1,  0b10001110, 0x08, 0);
                break;
            case 34:
                set_interrupt_idt(i, (uintptr_t)&irq2,  0b10001110, 0x08, 0);
                break;
            case 35:
                set_interrupt_idt(i, (uintptr_t)&irq3,  0b10001110, 0x08, 0);
                break;
            case 36:
                set_interrupt_idt(i, (uintptr_t)&irq4,  0b10001110, 0x08, 0);
                break;
            case 37:
                set_interrupt_idt(i, (uintptr_t)&irq5,  0b10001110, 0x08, 0);
                break;
            case 38:
                set_interrupt_idt(i, (uintptr_t)&irq6,  0b10001110, 0x08, 0);
                break;
            case 39:
                set_interrupt_idt(i, (uintptr_t)&irq7,  0b10001110, 0x08, 0);
                break;
            case 40:
                set_interrupt_idt(i, (uintptr_t)&irq8,  0b10001110, 0x08, 0);
                break;
            case 41:
                set_interrupt_idt(i, (uintptr_t)&irq10, 0b10001110, 0x08, 0);
                break;
            case 42:
                set_interrupt_idt(i, (uintptr_t)&irq11, 0b10001110, 0x08, 0);
                break;
            case 43:
                set_interrupt_idt(i, (uintptr_t)&irq12, 0b10001110, 0x08, 0);
                break;
            case 44:
                set_interrupt_idt(i, (uintptr_t)&irq13, 0b10001110, 0x08, 0);
                break;
            case 45:
                set_interrupt_idt(i, (uintptr_t)&irq14, 0b10001110, 0x08, 0);
                break;
            case 46:
                set_interrupt_idt(i, (uintptr_t)&irq16, 0b10001110, 0x08, 0);
                break;
            case 0xA7:
                set_interrupt_idt(i, (uintptr_t)&syscallint, 0b11101111, 0x08, 0);
                break;
            default:
                if (i >= 0x20 && i < 0x28) {
                    set_interrupt_idt(i, (uintptr_t)&irqmaslabel, 0b10001110, 0x08, 0);
                }/* else if (i >= 0x28 && i <= 0x2F) {
                    set_interrupt_idt(i, (uintptr_t)&irqslavelabel, 0b10001110, 0x08, 0);
                } else {
                    set_interrupt_idt(i, (uintptr_t)&intlabel, 0b10001110, 0x08, 0);
                }*/
                break;
        }
    }
    set_idt((uintptr_t)&itr);
}