%define ATOMIC_OBJ rdi
%define ATOMIC_EXPECTED rsi
%define ATOMIC_VAL_BYTE sil
%define ATOMIC_VAL_DWORD esi
%define ATOMIC_VAL_QWORD rsi
%define ATOMIC_DESIRED_BYTE dl
%define ATOMIC_DESIRED_DWORD edx
%define ATOMIC_DESIRED_QWORD rdx

%macro FUNC_GLOBAL 1
global %1:function (%1.end - %1)
%endmacro

%include "atomic.inc"
