section .text

global ldg_prefetch_cache:function (ldg_prefetch_cache.end - ldg_prefetch_cache)
ldg_prefetch_cache:
    prefetcht0 [rdi]
    ret
.end:

global ldg_prefetch_stream:function (ldg_prefetch_stream.end - ldg_prefetch_stream)
ldg_prefetch_stream:
    prefetchnta [rdi]
    ret
.end:
