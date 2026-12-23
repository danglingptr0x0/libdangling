section .text

global ldg_fence_ret:function (ldg_fence_ret.end - ldg_fence_ret)
ldg_fence_ret:
    ret
.end:

global ldg_fence_full:function (ldg_fence_full.end - ldg_fence_full)
ldg_fence_full:
    mfence
    ret
.end:

global ldg_fence_st:function (ldg_fence_st.end - ldg_fence_st)
ldg_fence_st:
    sfence
    ret
.end:

global ldg_fence_ld:function (ldg_fence_ld.end - ldg_fence_ld)
ldg_fence_ld:
    lfence
    ret
.end:
