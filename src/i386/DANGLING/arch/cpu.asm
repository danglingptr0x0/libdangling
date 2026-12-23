%include "dangling/core/err.inc"

%define LDG_CPU_CPL_MASK 3
%define CPU_CR0_PROTECTION_EN 1
%define CPU_CPUID_LEAF_FEAT 1
%define CPU_CPUID_REGS_SIZE 16
%define CPU_CPUID_REGS_EDX 12
%define CPU_CR4_FEAT_MASK 0x20DE

extern ldg_cpuid

section .text

cpu_priv_ck:
    mov eax, cs
    test al, LDG_CPU_CPL_MASK
    jz .priv_ok
    smsw ax
    test al, CPU_CR0_PROTECTION_EN
    jz .priv_ok
    mov eax, LDG_ERR_DENIED
    ret
.priv_ok:
    xor eax, eax
    ret

global ldg_cpu_cr0_get
ldg_cpu_cr0_get:
    mov edx, [esp+4]
    test edx, edx
    jz .cr0_null_err
    xor eax, eax
    mov [edx], eax
    call cpu_priv_ck
    test eax, eax
    jnz .cr0_done
    mov eax, cr0
    mov [edx], eax
    xor eax, eax
.cr0_done:
    ret
.cr0_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_cpu_cr3_get
ldg_cpu_cr3_get:
    mov edx, [esp+4]
    test edx, edx
    jz .cr3_null_err
    xor eax, eax
    mov [edx], eax
    call cpu_priv_ck
    test eax, eax
    jnz .cr3_done
    mov eax, cr3
    mov [edx], eax
    xor eax, eax
.cr3_done:
    ret
.cr3_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_cpu_cr4_get
ldg_cpu_cr4_get:
    mov edx, [esp+4]
    test edx, edx
    jz .cr4_null_err
    xor eax, eax
    mov [edx], eax
    call cpu_priv_ck
    test eax, eax
    jnz .cr4_done
    sub esp, CPU_CPUID_REGS_SIZE
    mov eax, esp
    push edx
    push eax
    xor eax, eax
    push eax
    push dword CPU_CPUID_LEAF_FEAT
    call ldg_cpuid
    pop edx
    pop edx
    pop edx
    pop edx
    mov ecx, [esp + CPU_CPUID_REGS_EDX]
    add esp, CPU_CPUID_REGS_SIZE
    test eax, eax
    jnz .cr4_done
    test ecx, CPU_CR4_FEAT_MASK
    jz .cr4_unsupported_err
    mov eax, cr4
    mov [edx], eax
    xor eax, eax
.cr4_done:
    ret
.cr4_unsupported_err:
    mov eax, LDG_ERR_UNSUPPORTED
    ret
.cr4_null_err:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret
