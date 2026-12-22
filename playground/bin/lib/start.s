.intel_syntax noprefix

.section .text.entry,"ax"
.global _start
.type _start, @function

_start:
    mov rdi, [rsp]
    lea rsi, [rsp + 8]
    lea rdx, [rsi + rdi*8 + 8]
    and rsp, -16

    call main
    call _exit
1:
    pause
    jmp 1b
_exit:
    mov rax, 13
    syscall

.size _start, .-_start