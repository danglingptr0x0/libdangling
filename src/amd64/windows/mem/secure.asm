%include "dangling/core/err.inc"

section .text

global ldg_mem_secure_zero
ldg_mem_secure_zero:
    test rcx, rcx
    jz .null_err
    test rdx, rdx
    jz .invalid_err

    mov r10, rcx
    mov rcx, rdx
    xor eax, eax

    mov rdx, rcx
    shr rcx, 3
    test rcx, rcx
    jz .byte_loop_setup

.qword_loop:
    mov qword [r10], rax
    add r10, 8
    dec rcx
    jnz .qword_loop

.byte_loop_setup:
    mov rcx, rdx
    and rcx, 7
    test rcx, rcx
    jz .clear_regs

.byte_loop:
    mov byte [r10], al
    inc r10
    dec rcx
    jnz .byte_loop

.clear_regs:
    mfence

    xor eax, eax
    xor ecx, ecx
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d

    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5

.done:
    ret

.null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

.invalid_err:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret

global ldg_mem_secure_cpy
ldg_mem_secure_cpy:
    test rcx, rcx
    jz .copy_null_err
    test rdx, rdx
    jz .copy_null_err
    test r8, r8
    jz .copy_invalid_err

    mov rax, rcx
    sub rax, rdx
    jbe .copy_start
    cmp rax, r8
    jb .copy_invalid_err

.copy_start:
    mov r10, rcx
    mov r11, rdx
    mov rcx, r8

    mov r8, rcx
    shr rcx, 3
    test rcx, rcx
    jz .copy_byte_setup

.copy_qword_loop:
    mov rax, qword [r11]
    mov qword [r10], rax
    add r10, 8
    add r11, 8
    dec rcx
    jnz .copy_qword_loop

.copy_byte_setup:
    mov rcx, r8
    and rcx, 7
    test rcx, rcx
    jz .copy_clear_regs

.copy_byte_loop:
    mov al, byte [r11]
    mov byte [r10], al
    inc r10
    inc r11
    dec rcx
    jnz .copy_byte_loop

.copy_clear_regs:
    mfence

    xor eax, eax
    xor ecx, ecx
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d

    pxor xmm0, xmm0
    pxor xmm1, xmm1
    pxor xmm2, xmm2
    pxor xmm3, xmm3
    pxor xmm4, xmm4
    pxor xmm5, xmm5

.copy_done:
    ret

.copy_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

.copy_invalid_err:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret

global ldg_mem_secure_cmp
ldg_mem_secure_cmp:
    test rcx, rcx
    jz .cmp_null_err
    test rdx, rdx
    jz .cmp_null_err
    test r9, r9
    jz .cmp_null_err

    mov dword [r9], 0
    test r8, r8
    jz .cmp_invalid_err

    mov r10, rcx
    mov r11, rdx
    mov rcx, r8

    xor eax, eax

.cmp_loop:
    mov r8b, byte [r10]
    xor r8b, byte [r11]
    or al, r8b
    inc r10
    inc r11
    dec rcx
    jnz .cmp_loop

    mov r8b, al
    shr r8b, 4
    or al, r8b
    mov r8b, al
    shr r8b, 2
    or al, r8b
    mov r8b, al
    shr r8b, 1
    or al, r8b
    and eax, 1

    mov dword [r9], eax

    xor eax, eax
    xor ecx, ecx
    xor edx, edx
    xor r8d, r8d
    xor r10d, r10d
    xor r11d, r11d

    ret

.cmp_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

.cmp_invalid_err:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret

global ldg_mem_secure_cmov
ldg_mem_secure_cmov:
    test rcx, rcx
    jz .cmov_null_err
    test rdx, rdx
    jz .cmov_null_err
    test r8, r8
    jz .cmov_invalid_err

    mov r10, rcx
    mov r11, rdx

    movzx r9d, r9b
    neg r9d
    sbb r9d, r9d
    mov rcx, r8
    xor eax, eax

.cmov_loop:
    mov al, byte [r10]
    xor al, byte [r11]
    and al, r9b
    xor byte [r10], al
    inc r10
    inc r11
    dec rcx
    jnz .cmov_loop

    mfence

    xor eax, eax
    xor ecx, ecx
    xor edx, edx
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d
    xor r11d, r11d

    ret

.cmov_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

.cmov_invalid_err:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret

global ldg_mem_secure_eq_is
ldg_mem_secure_eq_is:
    test rcx, rcx
    jz .eq_null
    test rdx, rdx
    jz .eq_null
    test r8, r8
    jz .eq_zero_len

    mov r10, rcx
    mov r11, rdx
    mov rcx, r8
    xor eax, eax

.eq_loop:
    mov r8b, byte [r10]
    xor r8b, byte [r11]
    or al, r8b
    inc r10
    inc r11
    dec rcx
    jnz .eq_loop

    mov r8b, al
    shr r8b, 4
    or al, r8b
    mov r8b, al
    shr r8b, 2
    or al, r8b
    mov r8b, al
    shr r8b, 1
    or al, r8b
    and eax, 1
    xor eax, 1

    xor ecx, ecx
    xor edx, edx
    xor r8d, r8d
    xor r10d, r10d
    xor r11d, r11d

    ret

.eq_null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

.eq_zero_len:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret
