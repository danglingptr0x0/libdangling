    .text
    .p2align 3

    .globl ldg_cpu_spin
    .type ldg_cpu_spin,@function
ldg_cpu_spin:
    ret
.Lcpu_spin_end:
    .size ldg_cpu_spin, .Lcpu_spin_end-ldg_cpu_spin
