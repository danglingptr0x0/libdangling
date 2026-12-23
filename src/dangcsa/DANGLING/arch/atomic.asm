    .text
    .p2align 3

    .equ ATOMIC_TRUTH_TRUE, 1
    .equ ATOMIC_TRUTH_FALSE, 0
    .equ ATOMIC_IRQ_EN_Q3, 0x0001
    .equ ATOMIC_IRQ_EN_Q1, 0x8000
    .equ ATOMIC_IRQ_EN_Q0, 0x0018
    .equ ATOMIC_IRQ_EN_OFF, 0

    .macro ATOMIC_FUNC_BEGIN name
    .globl \name
    .type \name,@function
\name:
    .endm

    .macro ATOMIC_FUNC_END name
.L\name\()_end:
    .size \name, .L\name\()_end-\name
    .endm

    .macro ATOMIC_IRQ_OFF
    cpy i tdr2, 0
    cpy q3 i tdr2, ATOMIC_IRQ_EN_Q3
    cpy q1 i tdr2, ATOMIC_IRQ_EN_Q1
    cpy q0 i tdr2, ATOMIC_IRQ_EN_Q0
    cpy i tdr4, ATOMIC_IRQ_EN_OFF
    ld q tdr3, [tdr2 + 0]
    st q [tdr2 + 0], tdr4
    .endm

    .macro ATOMIC_IRQ_RESTORE
    st q [tdr2 + 0], tdr3
    .endm

    .macro ATOMIC_LDST_DEF type, ldw, stw
    ATOMIC_FUNC_BEGIN ldg_atomic_\type\()_ld_get
    ld \ldw dr0, [dr0 + 0]
    ret
    ATOMIC_FUNC_END ldg_atomic_\type\()_ld_get

    ATOMIC_FUNC_BEGIN ldg_atomic_\type\()_st_set
    st \stw [dr0 + 0], dr1
    ret
    ATOMIC_FUNC_END ldg_atomic_\type\()_st_set

    ATOMIC_FUNC_BEGIN ldg_atomic_\type\()_cas_is
    ld \ldw tdr0, [dr1 + 0]
    ATOMIC_IRQ_OFF
    ld \ldw tdr1, [dr0 + 0]
    jmp rel ne tdr0, tdr1, .Lcas_miss\@
    st \stw [dr0 + 0], dr2
    ATOMIC_IRQ_RESTORE
    cpy i dr0, ATOMIC_TRUTH_TRUE
    ret
.Lcas_miss\@:
    ATOMIC_IRQ_RESTORE
    st \stw [dr1 + 0], tdr1
    cpy i dr0, ATOMIC_TRUTH_FALSE
    ret
    ATOMIC_FUNC_END ldg_atomic_\type\()_cas_is
    .endm

    .macro ATOMIC_ADD_DEF type, ldw, stw
    ATOMIC_FUNC_BEGIN ldg_atomic_\type\()_add_get
    ATOMIC_IRQ_OFF
    ld \ldw tdr0, [dr0 + 0]
    cpy tdr1, tdr0
    add tdr1, dr1
    st \stw [dr0 + 0], tdr1
    ATOMIC_IRQ_RESTORE
    cpy dr0, tdr0
    ret
    ATOMIC_FUNC_END ldg_atomic_\type\()_add_get

    ATOMIC_FUNC_BEGIN ldg_atomic_\type\()_sub_get
    ATOMIC_IRQ_OFF
    ld \ldw tdr0, [dr0 + 0]
    cpy tdr1, tdr0
    sub tdr1, dr1
    st \stw [dr0 + 0], tdr1
    ATOMIC_IRQ_RESTORE
    cpy dr0, tdr0
    ret
    ATOMIC_FUNC_END ldg_atomic_\type\()_sub_get
    .endm

    ATOMIC_LDST_DEF uint8, bu, b
    ATOMIC_LDST_DEF uint32, du, d
    ATOMIC_LDST_DEF uint64, q, q
    ATOMIC_LDST_DEF uintptr, q, q

    ATOMIC_ADD_DEF uint8, bu, b
    ATOMIC_ADD_DEF uint32, du, d
    ATOMIC_ADD_DEF uint64, q, q
