.intel_syntax noprefix

.global enter_user_mode
.type enter_user_mode, @function

.section .text
enter_user_mode:
    # USER_DS (selector 0x18, RPL 3) must occupy the data descriptor at 0x1b.
    # USER_CS (selector 0x20, RPL 3) is the code descriptor at 0x23.
    mov ax, 0x1b
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push 0x1b
    push rsi
    pushfq
    pop rax
    mov rdx, 0x3500
    not rdx
    and rax, rdx
    or rax, 0x200
    push rax
    push 0x23
    push rdi
    iretq

.size enter_user_mode, .-enter_user_mode
