section .text
global asm_copy

asm_copy:
    xor rcx, rcx
.loop:
    cmp rcx, rdx
    je .done
    mov al, [rdi + rcx]
    mov [rsi + rcx], al
    inc rcx
    jmp .loop
.done:
    ret