%define STORE_DISK_QWORD_BYTES 8

section .text

global ldg_store_disk_crc_hw
ldg_store_disk_crc_hw:
    mov eax, ecx
    not eax
    cmp r8, STORE_DISK_QWORD_BYTES
    jb .byte_tail

.qword_loop:
    crc32 rax, qword [rdx]
    add rdx, STORE_DISK_QWORD_BYTES
    sub r8, STORE_DISK_QWORD_BYTES
    cmp r8, STORE_DISK_QWORD_BYTES
    jae .qword_loop

.byte_tail:
    test r8, r8
    jz .done

.byte_loop:
    crc32 eax, byte [rdx]
    inc rdx
    dec r8
    jnz .byte_loop

.done:
    not eax
    ret
