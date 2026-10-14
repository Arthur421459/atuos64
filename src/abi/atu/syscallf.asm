section .text
global atuos_syscall
global atuos_syscall_noret

atuos_syscall:
    mov rax, [rsp+8] ; get arg
    mov r10, rcx

    syscall
ret

atuos_syscall_noret:
    mov rax, [rsp+8] ; get arg
    mov r10, rcx

    syscall
