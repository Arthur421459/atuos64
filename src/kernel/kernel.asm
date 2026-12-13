[bits 64]

section .text

global int0
global int1
global int2
global int3
global int4
global int5
global int6
global int7
global int8
global int10
global int11
global int12
global int13
global int14
global int16
global int17
global int18
global int19
global int20
global int21


global irq0
global irq1
global irq2
global irq3
global irq4
global irq5
global irq6
global irq7
global irq8
global irq9
global irq10
global irq11
global irq12
global irq13
global irq14
global irq15
global irq16


global irqmaslabel
global irqslavelabel
global intlabel

global syscallint
global sys_call

global kmain
global start_program

extern int_handler
extern irq_handler
extern syscall_handler
extern syscallintc

extern kernel_main

kmain:
    jmp kernel_main
    .a:
        hlt
        jmp .a




enable_sse:
    mov rax, cr0
    and ax, 0xfffb
    or ax, 2
    mov cr0, rax

    mov rax, cr4
    or rax, 3 << 9
    mov cr4, rax
ret

start_program:
    mov cr3, rdi
    mov rsp, rcx

    call enable_sse

    mov rax, 0x23 ; ss
    push rax

    push rsi ; stack

    mov rax, 0x2 ; RFLAGS
    push rax

    mov rax, 0x1b ; CS
    push rax

    push rdx ; EIP
    iretq


int0:
    push qword 0
    push qword 0
    jmp int_common

int1:
    push qword 0
    push qword 1
    jmp int_common

int2:
    push qword 0
    push qword 2
    jmp int_common

int3:
    push qword 0
    push qword 3
    jmp int_common

int4:
    push qword 0
    push qword 4
    jmp int_common

int5:
    push qword 0
    push qword 5
    jmp int_common

int6:
    push qword 0
    push qword 6
    jmp int_common

int7:
    push qword 0
    push qword 7
    jmp int_common

int8:
    pop rax
    mov rbx, 0xABCDEF
    hlt

int10:
    push qword 10
    jmp int_common

int11:
    push qword 11
    jmp int_common

int12:
    push qword 12
    jmp int_common

int13:
    push qword 13
    jmp int_common

int14:
    push qword 14
    jmp int_common

int16:
    push qword 0
    push qword 16
    jmp int_common
int17:
    push qword 17
    jmp int_common

int18:
    push qword 0
    push qword 18
    jmp int_common

int19:
    push qword 0
    push qword 19
    jmp int_common

int20:
    push qword 0
    push qword 20
    jmp int_common

int21:
    push qword 21
    jmp int_common

int_common:
    test byte [rsp + 24], 3
    jz .a
    swapgs
    .a:
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, rsp
    call int_handler

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16
    
    test byte [rsp + 24], 3
    jz .b
    swapgs
    .b:
iretq

intlabel:
iretq

syscallint:
    swapgs

    push rcx
    push r11

    push rdi
    push rsi
    push rdx
    push r10
    push r8
    push r9
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15

    mov rcx, r10

    call syscall_handler

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop r9
    pop r8
    pop r10
    pop rdx
    pop rsi
    pop rdi

    pop rcx
    pop r11

    swapgs
iretq

sys_call:
    swapgs
    mov [gs:16], rsp ; save user stack
    mov rsp, [gs:24] ; Finally stack! :D
    sti

    push rcx
    push r11

    push rdi
    push rsi
    push rdx
    push r10
    push r8
    push r9
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15

    mov rcx, r10

    push rax

    call syscall_handler

    add rsp, 8

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    pop r9
    pop r8
    pop r10
    pop rdx
    pop rsi
    pop rdi

    pop r11
    pop rcx

    cli

    mov rsp, [gs:16] ; get user stack
    swapgs
o64 sysret

irqmaslabel:
    push rax
    xor rax, rax
    mov al, 0x20
    out 0x20, al
    pop rax
iretq
irqslavelabel:
    push rax
    xor rax, rax
    mov al, 0x20
    out 0xA0, al
    out 0x20, al
    pop rax
iretq

irq0:
    push qword 0
    jmp irq_common

irq1:
    push qword 1
    jmp irq_common

irq2:
    push qword 2
    jmp irq_common

irq3:
    push qword 3
    jmp irq_common

irq4:
    push qword 4
    jmp irq_common

irq5:
    push qword 5
    jmp irq_common

irq6:
    push qword 6
    jmp irq_common

irq7:
    push qword 7
    jmp irq_common

irq8:
    push qword 8
    jmp irq_common

irq9:
    push qword 9
    jmp irq_common

irq10:
    push qword 10
    jmp irq_common

irq11:
    push qword 11
    jmp irq_common

irq12:
    push qword 12
    jmp irq_common

irq13:
    push qword 13
    jmp irq_common

irq14:
    push qword 14
    jmp irq_common

irq15:
    push qword 15
    jmp irq_common

irq16:
    push qword 16
    jmp irq_common


irq_common:
    test byte [rsp + 16], 3
    jz .a
    swapgs
    .a:
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, rsp
    call irq_handler

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 8

    test byte [rsp + 16], 3
    jz .b
    swapgs
    .b:
iretq