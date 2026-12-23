section .text

global ldg_prefetch_cache
ldg_prefetch_cache:
    prefetcht0 [rcx]
    ret

global ldg_prefetch_stream
ldg_prefetch_stream:
    prefetchnta [rcx]
    ret
