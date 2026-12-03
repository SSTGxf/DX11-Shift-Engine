// Portable AArch64 assembly macros supporting Apple Silicon (Mach-O) and
// Linux/Android ARM64 (ELF) with identical instruction bodies.
#pragma once

#if defined(__APPLE__)
#define ASM_SYM(name) _##name
.macro _shift_asm_func_begin name
    .section __TEXT,__text,regular,pure_instructions
    .globl _\name
    .p2align 4
_\name:
.endm
#define ASM_FUNC_BEGIN(name) _shift_asm_func_begin name
#define ASM_FUNC_END(name)
#define ASM_RODATA .section __TEXT,__const
#else
// Mark stack non-executable for ELF linkers (Linux / Android) and immediately
// return to .text so subsequent code/literal pools stay in the text section.
.section .note.GNU-stack,"",%progbits
.text
#define ASM_SYM(name) name
.macro _shift_asm_func_begin name
    .text
    .globl \name
    .type \name, %function
    .p2align 4
\name:
.endm
.macro _shift_asm_func_end name
    .size \name, .-\name
.endm
#define ASM_FUNC_BEGIN(name) _shift_asm_func_begin name
#define ASM_FUNC_END(name) _shift_asm_func_end name
#define ASM_RODATA .section .rodata
#endif
