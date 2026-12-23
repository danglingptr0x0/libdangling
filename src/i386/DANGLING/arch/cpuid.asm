%include "dangling/core/err.inc"

%define LDG_CPUID_EFLAGS_AC 0x00040000
%define LDG_CPUID_EFLAGS_ID 0x00200000
%define LDG_CPUID_EFLAGS_PROBE (LDG_CPUID_EFLAGS_AC | LDG_CPUID_EFLAGS_ID)

section .text

global ldg_cpuid_eflags_probe
ldg_cpuid_eflags_probe:
    mov edx, [esp+4]
    test edx, edx
    jz .probe_null_err
    pushfd
    pop eax
    mov ecx, eax
    xor eax, LDG_CPUID_EFLAGS_PROBE
    push eax
    popfd
    pushfd
    pop eax
    push ecx
    popfd
    xor eax, ecx
    and eax, LDG_CPUID_EFLAGS_PROBE
    mov [edx], eax
    xor eax, eax
    ret
.probe_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_cpuid
ldg_cpuid:
    mov edx, [esp+12]
    test edx, edx
    jz .cpuid_null_err
    pushfd
    pop eax
    mov ecx, eax
    xor eax, LDG_CPUID_EFLAGS_ID
    push eax
    popfd
    pushfd
    pop eax
    push ecx
    popfd
    xor eax, ecx
    test eax, LDG_CPUID_EFLAGS_ID
    jz .cpuid_absent_err
    push ebx
    push esi
    mov esi, [esp+20]
    mov eax, [esp+12]
    mov ecx, [esp+16]
    cpuid
    mov [esi], eax
    mov [esi+4], ebx
    mov [esi+8], ecx
    mov [esi+12], edx
    pop esi
    pop ebx
    xor eax, eax
    ret
.cpuid_absent_err:
    xor eax, eax
    mov [edx], eax
    mov [edx+4], eax
    mov [edx+8], eax
    mov [edx+12], eax
    mov eax, LDG_ERR_UNSUPPORTED
    ret
.cpuid_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
