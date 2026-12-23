section .text

global ldg_fence_ret
ldg_fence_ret:
    ret

global ldg_fence_full
ldg_fence_full:
    mfence
    ret

global ldg_fence_st
ldg_fence_st:
    sfence
    ret

global ldg_fence_ld
ldg_fence_ld:
    lfence
    ret
