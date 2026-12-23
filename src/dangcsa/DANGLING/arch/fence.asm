    .text
    .p2align 3

    .globl ldg_fence_ret
    .type ldg_fence_ret,@function
ldg_fence_ret:
    ret
.Lfence_ret_end:
    .size ldg_fence_ret, .Lfence_ret_end-ldg_fence_ret

    .globl ldg_fence_full
    .type ldg_fence_full,@function
ldg_fence_full:
    ret
.Lfence_full_end:
    .size ldg_fence_full, .Lfence_full_end-ldg_fence_full

    .globl ldg_fence_st
    .type ldg_fence_st,@function
ldg_fence_st:
    ret
.Lfence_st_end:
    .size ldg_fence_st, .Lfence_st_end-ldg_fence_st

    .globl ldg_fence_ld
    .type ldg_fence_ld,@function
ldg_fence_ld:
    ret
.Lfence_ld_end:
    .size ldg_fence_ld, .Lfence_ld_end-ldg_fence_ld
