section .text

%define ATOMIC_TRUTH_FALSE 0
%define ATOMIC_TRUTH_TRUE 1

%macro ATOMIC_EXT_uint8 0
    movzx eax, al
%endmacro

%macro ATOMIC_EXT_uint32 0
%endmacro

%macro ATOMIC_EXT_uint64 0
%endmacro

%macro ATOMIC_EXT_uintptr 0
%endmacro

%macro ATOMIC_LDST_DEF 5
FUNC_GLOBAL ldg_atomic_%1_ld_get
ldg_atomic_%1_ld_get:
    mov %3, %2 [ATOMIC_OBJ]
    ATOMIC_EXT_%1
    ret
.end:

FUNC_GLOBAL ldg_atomic_%1_st_set
ldg_atomic_%1_st_set:
    xchg %2 [ATOMIC_OBJ], %4
    ret
.end:

FUNC_GLOBAL ldg_atomic_%1_cas_is
ldg_atomic_%1_cas_is:
    mov %3, %2 [ATOMIC_EXPECTED]
    lock cmpxchg %2 [ATOMIC_OBJ], %5
    je %%hit
    mov %2 [ATOMIC_EXPECTED], %3
    mov eax, ATOMIC_TRUTH_FALSE
    ret
%%hit:
    mov eax, ATOMIC_TRUTH_TRUE
    ret
.end:
%endmacro

%macro ATOMIC_ADD_DEF 4
FUNC_GLOBAL ldg_atomic_%1_add_get
ldg_atomic_%1_add_get:
    mov %3, %4
    lock xadd %2 [ATOMIC_OBJ], %3
    ATOMIC_EXT_%1
    ret
.end:

FUNC_GLOBAL ldg_atomic_%1_sub_get
ldg_atomic_%1_sub_get:
    mov %3, %4
    neg %3
    lock xadd %2 [ATOMIC_OBJ], %3
    ATOMIC_EXT_%1
    ret
.end:
%endmacro

ATOMIC_LDST_DEF uint8, byte, al, ATOMIC_VAL_BYTE, ATOMIC_DESIRED_BYTE
ATOMIC_LDST_DEF uint32, dword, eax, ATOMIC_VAL_DWORD, ATOMIC_DESIRED_DWORD
ATOMIC_LDST_DEF uint64, qword, rax, ATOMIC_VAL_QWORD, ATOMIC_DESIRED_QWORD
ATOMIC_LDST_DEF uintptr, qword, rax, ATOMIC_VAL_QWORD, ATOMIC_DESIRED_QWORD

ATOMIC_ADD_DEF uint8, byte, al, ATOMIC_VAL_BYTE
ATOMIC_ADD_DEF uint32, dword, eax, ATOMIC_VAL_DWORD
ATOMIC_ADD_DEF uint64, qword, rax, ATOMIC_VAL_QWORD
