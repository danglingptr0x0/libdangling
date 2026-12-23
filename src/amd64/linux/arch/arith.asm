%include "dangling/core/err.inc"

%define ARITH_MXCSR_SLOT rsp - 8

%macro FUNC_GLOBAL 1
global %1:function (%1.end - %1)
%endmacro

%macro ARGUMENT_LD 0
    mov r9, rdx
    mov r10, rdi
    mov r11, rsi
%endmacro

%macro ARGUMENT_LD4 0
    mov r10, rdi
    mov r11, rsi
    mov r9, rdx
    mov r8, rcx
%endmacro

%macro ARGUMENT_LD_D1 0
    mov r10, rdi
%endmacro

section .text

FUNC_GLOBAL ldg_arith_uint32_add
ldg_arith_uint32_add:
    test rdx, rdx
    jz .null
    mov dword [rdx], 0
    mov eax, edi
    add eax, esi
    jc .overflow
    mov dword [rdx], eax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

FUNC_GLOBAL ldg_arith_uint32_sub
ldg_arith_uint32_sub:
    test rdx, rdx
    jz .null
    mov dword [rdx], 0
    mov eax, edi
    sub eax, esi
    jc .overflow
    mov dword [rdx], eax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

FUNC_GLOBAL ldg_arith_uint32_mul
ldg_arith_uint32_mul:
    test rdx, rdx
    jz .null
    mov r8, rdx
    mov dword [r8], 0
    mov eax, edi
    mul esi
    jc .overflow
    mov dword [r8], eax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

FUNC_GLOBAL ldg_arith_uint32_div
ldg_arith_uint32_div:
    test rdx, rdx
    jz .null
    mov r8, rdx
    mov dword [r8], 0
    test esi, esi
    jz .div_zero
    mov eax, edi
    xor edx, edx
    div esi
    mov dword [r8], eax
    xor eax, eax
    ret
.div_zero:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

FUNC_GLOBAL ldg_arith_uint64_add
ldg_arith_uint64_add:
    test rdx, rdx
    jz .null
    mov qword [rdx], 0
    mov rax, rdi
    add rax, rsi
    jc .overflow
    mov qword [rdx], rax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

FUNC_GLOBAL ldg_arith_uint64_sub
ldg_arith_uint64_sub:
    test rdx, rdx
    jz .null
    mov qword [rdx], 0
    mov rax, rdi
    sub rax, rsi
    jc .overflow
    mov qword [rdx], rax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

FUNC_GLOBAL ldg_arith_uint64_mul
ldg_arith_uint64_mul:
    test rdx, rdx
    jz .null
    mov r8, rdx
    mov qword [r8], 0
    mov rax, rdi
    mul rsi
    jc .overflow
    mov qword [r8], rax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

FUNC_GLOBAL ldg_arith_uint64_div
ldg_arith_uint64_div:
    test rdx, rdx
    jz .null
    mov r8, rdx
    mov qword [r8], 0
    test rsi, rsi
    jz .div_zero
    mov rax, rdi
    xor edx, edx
    div rsi
    mov qword [r8], rax
    xor eax, eax
    ret
.div_zero:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
.end:

%include "arith_uint128_256.inc"
