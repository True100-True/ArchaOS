.intel_syntax noprefix

.section .text.entry,"ax"
.global _start
.type _start, @function

_start:
    xor rbp, rbp
    mov rdi, [rsp]              /* argc */
    lea rsi, [rsp + 8]          /* argv */
    lea rdx, [rsi + rdi*8 + 8]  /* envp */
    and rsp, -16
    call let_there_be_light

    mov rdi, rax                /* exit code, if you use one later */
    mov rax, 13                 /* exit syscall */
    syscall

.hang:
    pause
    jmp .hang

.size _start, .-_start