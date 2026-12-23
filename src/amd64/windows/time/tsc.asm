%include "dangling/core/err.inc"

%define UNWIND_REV 1
%define UNWIND_CODE_CUNT 1
%define UNWIND_NO_FRAME_REG 0
%define UNWIND_PUSH_RBX 0x30

section .text

global ldg_time_cycle_get
ldg_time_cycle_get:
    rdtsc
    shl rdx, 32
    or rax, rdx
    ret

global ldg_time_tsc_sample_get
ldg_time_tsc_sample_get:
    mov r8, rcx

    rdtscp
    shl rdx, 32
    or rax, rdx

    test r8, r8
    jz .done
    mov [r8], ecx

.done:
    ret

global ldg_time_tsc_serialize
ldg_time_tsc_serialize:
    push rbx
ldg_time_tsc_serialize_pushed:
    xor eax, eax
    cpuid
    pop rbx
    ret
ldg_time_tsc_serialize_end:

global ldg_time_tsc_serialized_sample_get
ldg_time_tsc_serialized_sample_get:
    mov r8, rcx

    lfence
    rdtscp
    shl rdx, 32
    or rax, rdx
    lfence

    test r8, r8
    jz .skip_store
    mov [r8], ecx

.skip_store:
    ret

global ldg_time_tsc_delta_get
ldg_time_tsc_delta_get:
    test r8, r8
    jz .delta_null_err
    mov qword [r8], 0
    cmp rdx, rcx
    jb .delta_range_err
    sub rdx, rcx
    mov [r8], rdx
    xor eax, eax
    ret

.delta_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

.delta_range_err:
    mov eax, LDG_ERR_RANGE
    ret

section .pdata rdata align=4
    dd ldg_time_tsc_serialize wrt ..imagebase
    dd ldg_time_tsc_serialize_end wrt ..imagebase
    dd ldg_time_tsc_serialize_unwind wrt ..imagebase

section .xdata rdata align=8
ldg_time_tsc_serialize_unwind:
    db UNWIND_REV
    db ldg_time_tsc_serialize_pushed - ldg_time_tsc_serialize
    db UNWIND_CODE_CUNT
    db UNWIND_NO_FRAME_REG
    db ldg_time_tsc_serialize_pushed - ldg_time_tsc_serialize
    db UNWIND_PUSH_RBX
    align 4, db 0
