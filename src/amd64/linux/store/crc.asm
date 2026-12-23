%define STORE_DISK_QWORD_BYTES 8

section .text

global ldg_store_disk_crc_hw:function hidden (ldg_store_disk_crc_hw.end - ldg_store_disk_crc_hw)
ldg_store_disk_crc_hw:
    mov eax, edi
    not eax
    cmp rdx, STORE_DISK_QWORD_BYTES
    jb .byte_tail

.qword_loop:
    crc32 rax, qword [rsi]
    add rsi, STORE_DISK_QWORD_BYTES
    sub rdx, STORE_DISK_QWORD_BYTES
    cmp rdx, STORE_DISK_QWORD_BYTES
    jae .qword_loop

.byte_tail:
    test rdx, rdx
    jz .done

.byte_loop:
    crc32 eax, byte [rsi]
    inc rsi
    dec rdx
    jnz .byte_loop

.done:
    not eax
    ret
.end:
