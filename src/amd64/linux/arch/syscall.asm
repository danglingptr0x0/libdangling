section .text

global ldg_syscall0:function (ldg_syscall0.end - ldg_syscall0)
ldg_syscall0:
    mov rax, rdi
    syscall
    ret
.end:

global ldg_syscall1:function (ldg_syscall1.end - ldg_syscall1)
ldg_syscall1:
    mov rax, rdi
    mov rdi, rsi
    syscall
    ret
.end:

global ldg_syscall2:function (ldg_syscall2.end - ldg_syscall2)
ldg_syscall2:
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    syscall
    ret
.end:

global ldg_syscall3:function (ldg_syscall3.end - ldg_syscall3)
ldg_syscall3:
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rdx, rcx
    syscall
    ret
.end:

global ldg_syscall4:function (ldg_syscall4.end - ldg_syscall4)
ldg_syscall4:
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rdx, rcx
    mov r10, r8
    syscall
    ret
.end:

global ldg_syscall5:function (ldg_syscall5.end - ldg_syscall5)
ldg_syscall5:
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rdx, rcx
    mov r10, r8
    mov r8, r9
    syscall
    ret
.end:

global ldg_syscall6:function (ldg_syscall6.end - ldg_syscall6)
ldg_syscall6:
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rdx, rcx
    mov r10, r8
    mov r8, r9
    mov r9, [rsp + 8]
    syscall
    ret
.end:

global ldg_rdtsc:function (ldg_rdtsc.end - ldg_rdtsc)
ldg_rdtsc:
    rdtsc
    shl rdx, 32
    or rax, rdx
    ret
.end:

global ldg_rdtscp:function (ldg_rdtscp.end - ldg_rdtscp)
ldg_rdtscp:
    rdtscp
    shl rdx, 32
    or rax, rdx
    test rdi, rdi
    jz .done
    mov [rdi], ecx
.done:
    ret
.end:
