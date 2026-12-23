%include "dangling/core/err.inc"

%define LDG_ARITH_I386_QWORD_BITS 64
%define LDG_ARITH_I386_QUOTIENT_BIT 1

section .text

global ldg_arith_uint32_add
ldg_arith_uint32_add:
    mov ecx, [esp+12]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    mov eax, [esp+4]
    add eax, [esp+8]
    jc .overflow
    mov [ecx], eax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint32_sub
ldg_arith_uint32_sub:
    mov ecx, [esp+12]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    mov eax, [esp+4]
    sub eax, [esp+8]
    jc .overflow
    mov [ecx], eax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint32_mul
ldg_arith_uint32_mul:
    mov ecx, [esp+12]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    mov eax, [esp+4]
    mul dword [esp+8]
    jc .overflow
    mov [ecx], eax
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint32_div
ldg_arith_uint32_div:
    mov ecx, [esp+12]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    cmp dword [esp+8], 0
    je .div_zero
    mov eax, [esp+4]
    xor edx, edx
    div dword [esp+8]
    mov [ecx], eax
    xor eax, eax
    ret
.div_zero:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint64_add
ldg_arith_uint64_add:
    mov ecx, [esp+20]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    mov dword [ecx+4], 0
    mov eax, [esp+4]
    mov edx, [esp+8]
    add eax, [esp+12]
    adc edx, [esp+16]
    jc .overflow
    mov [ecx], eax
    mov [ecx+4], edx
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint64_sub
ldg_arith_uint64_sub:
    mov ecx, [esp+20]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    mov dword [ecx+4], 0
    mov eax, [esp+4]
    mov edx, [esp+8]
    sub eax, [esp+12]
    sbb edx, [esp+16]
    jc .overflow
    mov [ecx], eax
    mov [ecx+4], edx
    xor eax, eax
    ret
.overflow:
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint64_mul
ldg_arith_uint64_mul:
    mov ecx, [esp+20]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    mov dword [ecx+4], 0
    push ebx
    push esi
    push edi
    mov esi, [esp+20]
    mov edi, [esp+28]
    test esi, esi
    jz .lhs_narrow
    test edi, edi
    jnz .overflow
    mov eax, esi
    mul dword [esp+24]
    jc .overflow
    mov ebx, eax
    jmp .low
.lhs_narrow:
    mov eax, edi
    mul dword [esp+16]
    jc .overflow
    mov ebx, eax
.low:
    mov eax, [esp+16]
    mul dword [esp+24]
    add edx, ebx
    jc .overflow
    mov ecx, [esp+32]
    mov [ecx], eax
    mov [ecx+4], edx
    pop edi
    pop esi
    pop ebx
    xor eax, eax
    ret
.overflow:
    pop edi
    pop esi
    pop ebx
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint128_add
ldg_arith_uint128_add:
    mov edx, [esp+4]
    test edx, edx
    jz .null
    mov ecx, [esp+8]
    test ecx, ecx
    jz .null
    cmp dword [esp+12], 0
    je .null
    push ebx
    push esi
    push edi
    mov eax, [edx]
    add eax, [ecx]
    mov ebx, [edx+4]
    adc ebx, [ecx+4]
    mov esi, [edx+8]
    adc esi, [ecx+8]
    mov edi, [edx+12]
    adc edi, [ecx+12]
    mov ecx, [esp+24]
    jc .overflow
    mov [ecx], eax
    mov [ecx+4], ebx
    mov [ecx+8], esi
    mov [ecx+12], edi
    pop edi
    pop esi
    pop ebx
    xor eax, eax
    ret
.overflow:
    xor eax, eax
    mov [ecx], eax
    mov [ecx+4], eax
    mov [ecx+8], eax
    mov [ecx+12], eax
    pop edi
    pop esi
    pop ebx
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global ldg_arith_uint128_sub
ldg_arith_uint128_sub:
    mov edx, [esp+4]
    test edx, edx
    jz .null
    mov ecx, [esp+8]
    test ecx, ecx
    jz .null
    cmp dword [esp+12], 0
    je .null
    push ebx
    push esi
    push edi
    mov eax, [edx]
    sub eax, [ecx]
    mov ebx, [edx+4]
    sbb ebx, [ecx+4]
    mov esi, [edx+8]
    sbb esi, [ecx+8]
    mov edi, [edx+12]
    sbb edi, [ecx+12]
    mov ecx, [esp+24]
    jc .overflow
    mov [ecx], eax
    mov [ecx+4], ebx
    mov [ecx+8], esi
    mov [ecx+12], edi
    pop edi
    pop esi
    pop ebx
    xor eax, eax
    ret
.overflow:
    xor eax, eax
    mov [ecx], eax
    mov [ecx+4], eax
    mov [ecx+8], eax
    mov [ecx+12], eax
    pop edi
    pop esi
    pop ebx
    mov eax, LDG_ERR_OVERFLOW
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

arith_uint64_div_compute:
    test ecx, ecx
    jnz .wide
    mov eax, edi
    xor edx, edx
    div ebx
    mov edi, eax
    mov eax, esi
    div ebx
    mov esi, eax
    mov eax, edx
    xor edx, edx
    ret
.wide:
    xor eax, eax
    xor edx, edx
    mov ebp, LDG_ARITH_I386_QWORD_BITS
.step:
    shl esi, 1
    rcl edi, 1
    rcl eax, 1
    rcl edx, 1
    jc .take
    cmp edx, ecx
    jb .next
    ja .take
    cmp eax, ebx
    jb .next
.take:
    sub eax, ebx
    sbb edx, ecx
    or esi, LDG_ARITH_I386_QUOTIENT_BIT
.next:
    dec ebp
    jnz .step
    ret

global ldg_arith_uint64_div
ldg_arith_uint64_div:
    mov ecx, [esp+20]
    test ecx, ecx
    jz .null
    mov dword [ecx], 0
    mov dword [ecx+4], 0
    mov eax, [esp+12]
    or eax, [esp+16]
    jz .div_zero
    push ebp
    push ebx
    push esi
    push edi
    mov esi, [esp+20]
    mov edi, [esp+24]
    mov ebx, [esp+28]
    mov ecx, [esp+32]
    call arith_uint64_div_compute
    mov ecx, [esp+36]
    mov [ecx], esi
    mov [ecx+4], edi
    pop edi
    pop esi
    pop ebx
    pop ebp
    xor eax, eax
    ret
.div_zero:
    mov eax, LDG_ERR_FUNC_ARG_INVALID
    ret
.null:
    mov eax, LDG_ERR_FUNC_ARG_NULL
    ret

global __udivdi3
__udivdi3:
    push ebp
    push ebx
    push esi
    push edi
    mov esi, [esp+20]
    mov edi, [esp+24]
    mov ebx, [esp+28]
    mov ecx, [esp+32]
    call arith_uint64_div_compute
    mov eax, esi
    mov edx, edi
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

global __umoddi3
__umoddi3:
    push ebp
    push ebx
    push esi
    push edi
    mov esi, [esp+20]
    mov edi, [esp+24]
    mov ebx, [esp+28]
    mov ecx, [esp+32]
    call arith_uint64_div_compute
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

global __divdi3
__divdi3:
    push ebp
    push ebx
    push esi
    push edi
    mov esi, [esp+20]
    mov edi, [esp+24]
    mov ebx, [esp+28]
    mov ecx, [esp+32]
    mov eax, edi
    xor eax, ecx
    push eax
    test edi, edi
    jns .numerator_pos
    neg esi
    adc edi, 0
    neg edi
.numerator_pos:
    test ecx, ecx
    jns .denominator_pos
    neg ebx
    adc ecx, 0
    neg ecx
.denominator_pos:
    call arith_uint64_div_compute
    pop eax
    test eax, eax
    jns .quotient_pos
    neg esi
    adc edi, 0
    neg edi
.quotient_pos:
    mov eax, esi
    mov edx, edi
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret

global __moddi3
__moddi3:
    push ebp
    push ebx
    push esi
    push edi
    mov esi, [esp+20]
    mov edi, [esp+24]
    mov ebx, [esp+28]
    mov ecx, [esp+32]
    push edi
    test edi, edi
    jns .numerator_pos
    neg esi
    adc edi, 0
    neg edi
.numerator_pos:
    test ecx, ecx
    jns .denominator_pos
    neg ebx
    adc ecx, 0
    neg ecx
.denominator_pos:
    call arith_uint64_div_compute
    pop ecx
    test ecx, ecx
    jns .remainder_pos
    neg eax
    adc edx, 0
    neg edx
.remainder_pos:
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
