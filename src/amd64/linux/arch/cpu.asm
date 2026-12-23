section .text

global ldg_cpu_spin:function (ldg_cpu_spin.end - ldg_cpu_spin)
ldg_cpu_spin:
    pause
    ret
.end:
