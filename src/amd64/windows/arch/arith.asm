%include "dangling/core/err.inc"

%define ARITH_MXCSR_SLOT rsp + 8
%define UNWIND_REV 1
%define UNWIND_NO_FRAME_REG 0
%define UNWIND_CODE_SIZE 2
%define UNWIND_PUSH_RBX 0x30
%define UNWIND_PUSH_R12 0xC0
%define UNWIND_PUSH_R13 0xD0
%define UNWIND_PUSH_R14 0xE0
%define UNWIND_PUSH_R15 0xF0
%define UNWIND_ALLOC_64 0x72

%macro FUNC_GLOBAL 1
global %1
%endmacro

%macro ARGUMENT_LD 0
    mov r9, r8
    mov r10, rcx
    mov r11, rdx
%endmacro

%macro ARGUMENT_LD4 0
    mov r10, rcx
    mov r11, rdx
    xchg r8, r9
%endmacro

%macro ARGUMENT_LD_D1 0
    mov r10, rdx
%endmacro

section .text

global ldg_arith_uint32_add
ldg_arith_uint32_add:
    test r8, r8
    jz .null
    mov dword [r8], 0
    mov eax, ecx
    add eax, edx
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

global ldg_arith_uint32_sub
ldg_arith_uint32_sub:
    test r8, r8
    jz .null
    mov dword [r8], 0
    mov eax, ecx
    sub eax, edx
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

global ldg_arith_uint32_mul
ldg_arith_uint32_mul:
    test r8, r8
    jz .null
    mov dword [r8], 0
    mov eax, ecx
    mul edx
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

global ldg_arith_uint32_div
ldg_arith_uint32_div:
    test r8, r8
    jz .null
    mov dword [r8], 0
    test edx, edx
    jz .div_zero
    mov r9d, edx
    mov eax, ecx
    xor edx, edx
    div r9d
    mov dword [r8], eax
    xor eax, eax
    ret
.div_zero:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint64_add
ldg_arith_uint64_add:
    test r8, r8
    jz .null
    mov qword [r8], 0
    mov rax, rcx
    add rax, rdx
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

global ldg_arith_uint64_sub
ldg_arith_uint64_sub:
    test r8, r8
    jz .null
    mov qword [r8], 0
    mov rax, rcx
    sub rax, rdx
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

global ldg_arith_uint64_mul
ldg_arith_uint64_mul:
    test r8, r8
    jz .null
    mov qword [r8], 0
    mov rax, rcx
    mul rdx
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

global ldg_arith_uint64_div
ldg_arith_uint64_div:
    test r8, r8
    jz .null
    mov qword [r8], 0
    test rdx, rdx
    jz .div_zero
    mov r9, rdx
    mov rax, rcx
    xor edx, edx
    div r9
    mov qword [r8], rax
    xor eax, eax
    ret
.div_zero:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

%include "arith_uint128_256.inc"

section .pdata rdata align=4
    dd ldg_arith_uint128_mul wrt ..imagebase
    dd ..@ldg_arith_uint128_mul_end wrt ..imagebase
    dd ..@ldg_arith_uint128_mul_unwind wrt ..imagebase
    dd ldg_arith_uint128_div wrt ..imagebase
    dd ..@ldg_arith_uint128_div_end wrt ..imagebase
    dd ..@ldg_arith_uint128_div_unwind wrt ..imagebase
    dd ldg_arith_uint256_mul wrt ..imagebase
    dd ..@ldg_arith_uint256_mul_end wrt ..imagebase
    dd ..@ldg_arith_uint256_mul_unwind wrt ..imagebase
    dd ldg_arith_uint256_div wrt ..imagebase
    dd ..@ldg_arith_uint256_div_end wrt ..imagebase
    dd ..@ldg_arith_uint256_div_unwind wrt ..imagebase
    dd ldg_arith_uint128_to_uint256_mul wrt ..imagebase
    dd ..@ldg_arith_uint128_to_uint256_mul_end wrt ..imagebase
    dd ..@ldg_arith_uint128_to_uint256_mul_unwind wrt ..imagebase
    dd ldg_arith_uint128_div_compute wrt ..imagebase
    dd ..@ldg_arith_uint128_div_compute_end wrt ..imagebase
    dd ..@ldg_arith_uint128_div_compute_unwind wrt ..imagebase
    dd ldg_arith_uint256_div_compute wrt ..imagebase
    dd ..@ldg_arith_uint256_div_compute_end wrt ..imagebase
    dd ..@ldg_arith_uint256_div_compute_unwind wrt ..imagebase

section .xdata rdata align=8
..@ldg_arith_uint128_mul_unwind:
    db UNWIND_REV
    db ..@ldg_arith_uint128_mul_pushed_r12 - ldg_arith_uint128_mul
    db (..@ldg_arith_uint128_mul_codes_end - ..@ldg_arith_uint128_mul_codes) / UNWIND_CODE_SIZE
    db UNWIND_NO_FRAME_REG
..@ldg_arith_uint128_mul_codes:
    db ..@ldg_arith_uint128_mul_pushed_r12 - ldg_arith_uint128_mul
    db UNWIND_PUSH_R12
    db ..@ldg_arith_uint128_mul_pushed_rbx - ldg_arith_uint128_mul
    db UNWIND_PUSH_RBX
..@ldg_arith_uint128_mul_codes_end:

align 4, db 0
..@ldg_arith_uint128_div_unwind:
    db UNWIND_REV
    db ..@ldg_arith_uint128_div_pushed_r14 - ldg_arith_uint128_div
    db (..@ldg_arith_uint128_div_codes_end - ..@ldg_arith_uint128_div_codes) / UNWIND_CODE_SIZE
    db UNWIND_NO_FRAME_REG
..@ldg_arith_uint128_div_codes:
    db ..@ldg_arith_uint128_div_pushed_r14 - ldg_arith_uint128_div
    db UNWIND_PUSH_R14
    db ..@ldg_arith_uint128_div_pushed_r13 - ldg_arith_uint128_div
    db UNWIND_PUSH_R13
    db ..@ldg_arith_uint128_div_pushed_r12 - ldg_arith_uint128_div
    db UNWIND_PUSH_R12
    db ..@ldg_arith_uint128_div_pushed_rbx - ldg_arith_uint128_div
    db UNWIND_PUSH_RBX
..@ldg_arith_uint128_div_codes_end:

align 4, db 0
..@ldg_arith_uint256_mul_unwind:
    db UNWIND_REV
    db ..@ldg_arith_uint256_mul_allocd - ldg_arith_uint256_mul
    db (..@ldg_arith_uint256_mul_codes_end - ..@ldg_arith_uint256_mul_codes) / UNWIND_CODE_SIZE
    db UNWIND_NO_FRAME_REG
..@ldg_arith_uint256_mul_codes:
    db ..@ldg_arith_uint256_mul_allocd - ldg_arith_uint256_mul
    db UNWIND_ALLOC_64
..@ldg_arith_uint256_mul_codes_end:

align 4, db 0
..@ldg_arith_uint256_div_unwind:
    db UNWIND_REV
    db ..@ldg_arith_uint256_div_allocd - ldg_arith_uint256_div
    db (..@ldg_arith_uint256_div_codes_end - ..@ldg_arith_uint256_div_codes) / UNWIND_CODE_SIZE
    db UNWIND_NO_FRAME_REG
..@ldg_arith_uint256_div_codes:
    db ..@ldg_arith_uint256_div_allocd - ldg_arith_uint256_div
    db UNWIND_ALLOC_64
    db ..@ldg_arith_uint256_div_pushed_r12 - ldg_arith_uint256_div
    db UNWIND_PUSH_R12
    db ..@ldg_arith_uint256_div_pushed_rbx - ldg_arith_uint256_div
    db UNWIND_PUSH_RBX
..@ldg_arith_uint256_div_codes_end:

align 4, db 0
..@ldg_arith_uint128_to_uint256_mul_unwind:
    db UNWIND_REV
    db ..@ldg_arith_uint128_to_uint256_mul_pushed_r12 - ldg_arith_uint128_to_uint256_mul
    db (..@ldg_arith_uint128_to_uint256_mul_codes_end - ..@ldg_arith_uint128_to_uint256_mul_codes) / UNWIND_CODE_SIZE
    db UNWIND_NO_FRAME_REG
..@ldg_arith_uint128_to_uint256_mul_codes:
    db ..@ldg_arith_uint128_to_uint256_mul_pushed_r12 - ldg_arith_uint128_to_uint256_mul
    db UNWIND_PUSH_R12
    db ..@ldg_arith_uint128_to_uint256_mul_pushed_rbx - ldg_arith_uint128_to_uint256_mul
    db UNWIND_PUSH_RBX
..@ldg_arith_uint128_to_uint256_mul_codes_end:

align 4, db 0
..@ldg_arith_uint128_div_compute_unwind:
    db UNWIND_REV
    db ..@ldg_arith_uint128_div_compute_pushed_r15 - ldg_arith_uint128_div_compute
    db (..@ldg_arith_uint128_div_compute_codes_end - ..@ldg_arith_uint128_div_compute_codes) / UNWIND_CODE_SIZE
    db UNWIND_NO_FRAME_REG
..@ldg_arith_uint128_div_compute_codes:
    db ..@ldg_arith_uint128_div_compute_pushed_r15 - ldg_arith_uint128_div_compute
    db UNWIND_PUSH_R15
    db ..@ldg_arith_uint128_div_compute_pushed_r14 - ldg_arith_uint128_div_compute
    db UNWIND_PUSH_R14
    db ..@ldg_arith_uint128_div_compute_pushed_r13 - ldg_arith_uint128_div_compute
    db UNWIND_PUSH_R13
    db ..@ldg_arith_uint128_div_compute_pushed_r12 - ldg_arith_uint128_div_compute
    db UNWIND_PUSH_R12
    db ..@ldg_arith_uint128_div_compute_pushed_rbx - ldg_arith_uint128_div_compute
    db UNWIND_PUSH_RBX
..@ldg_arith_uint128_div_compute_codes_end:

align 4, db 0
..@ldg_arith_uint256_div_compute_unwind:
    db UNWIND_REV
    db ..@ldg_arith_uint256_div_compute_allocd - ldg_arith_uint256_div_compute
    db (..@ldg_arith_uint256_div_compute_codes_end - ..@ldg_arith_uint256_div_compute_codes) / UNWIND_CODE_SIZE
    db UNWIND_NO_FRAME_REG
..@ldg_arith_uint256_div_compute_codes:
    db ..@ldg_arith_uint256_div_compute_allocd - ldg_arith_uint256_div_compute
    db UNWIND_ALLOC_64
    db ..@ldg_arith_uint256_div_compute_pushed_r13 - ldg_arith_uint256_div_compute
    db UNWIND_PUSH_R13
    db ..@ldg_arith_uint256_div_compute_pushed_r12 - ldg_arith_uint256_div_compute
    db UNWIND_PUSH_R12
    db ..@ldg_arith_uint256_div_compute_pushed_rbx - ldg_arith_uint256_div_compute
    db UNWIND_PUSH_RBX
..@ldg_arith_uint256_div_compute_codes_end:
align 4, db 0
