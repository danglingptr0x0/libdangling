%define ATOMIC_OBJ rcx
%define ATOMIC_EXPECTED rdx
%define ATOMIC_VAL_BYTE dl
%define ATOMIC_VAL_DWORD edx
%define ATOMIC_VAL_QWORD rdx
%define ATOMIC_DESIRED_BYTE r8b
%define ATOMIC_DESIRED_DWORD r8d
%define ATOMIC_DESIRED_QWORD r8

%macro FUNC_GLOBAL 1
global %1
%endmacro

%include "atomic.inc"
