%include "dangling/core/err.inc"

%define TSC_AUX_CPU_MASK 0xFFF

section .text

global ldg_time_cycle_get:function (ldg_time_cycle_get.end - ldg_time_cycle_get)
ldg_time_cycle_get:
    rdtsc
    shl rdx, 32
    or rax, rdx
    ret
.end:

global ldg_time_tsc_sample_get:function (ldg_time_tsc_sample_get.end - ldg_time_tsc_sample_get)
ldg_time_tsc_sample_get:
    rdtscp
    shl rdx, 32
    or rax, rdx

    test rdi, rdi
    jz .done
    and ecx, TSC_AUX_CPU_MASK
    mov [rdi], ecx

.done:
    ret
.end:

global ldg_time_tsc_serialize:function (ldg_time_tsc_serialize.end - ldg_time_tsc_serialize)
ldg_time_tsc_serialize:
    push rbx
    xor eax, eax
    cpuid
    pop rbx
    ret
.end:

global ldg_time_tsc_serialized_sample_get:function (ldg_time_tsc_serialized_sample_get.end - ldg_time_tsc_serialized_sample_get)
ldg_time_tsc_serialized_sample_get:
    lfence
    rdtscp
    shl rdx, 32
    or rax, rdx
    lfence

    test rdi, rdi
    jz .skip_store
    and ecx, TSC_AUX_CPU_MASK
    mov [rdi], ecx

.skip_store:
    ret
.end:

global ldg_time_tsc_delta_get:function (ldg_time_tsc_delta_get.end - ldg_time_tsc_delta_get)
ldg_time_tsc_delta_get:
    test rdx, rdx
    jz .delta_null_err
    mov qword [rdx], 0
    cmp rsi, rdi
    jb .delta_range_err
    sub rsi, rdi
    mov [rdx], rsi
    xor eax, eax
    ret

.delta_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

.delta_range_err:
    mov eax, LDG_ERR_RANGE
    ret
.end:
