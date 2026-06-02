.syntax unified
.cpu cortex-m4
.thumb

/* Definirea tablei de vectori */
.section .isr_vector, "a"
.global _isr_vector
_isr_vector:
    .word 0x20020000        /* SP (Stack Pointer) la sfarsitul RAM (128KB) */
    .word Reset_Handler + 1 /* Reset Handler (cu bitul Thumb setat) */

/* Codul propriu-zis */
.section .text
.global Reset_Handler
Reset_Handler:
    /* 1. Initializare Stack Pointer */
    ldr sp, =0x20020000
    
    /* 2. Initializare sectiune .data (din FLASH in RAM) */
    ldr r0, =_sdata
    ldr r1, =_edata
    ldr r2, =_sidata
copy_data:
    cmp r0, r1
    ittt lt
    ldrlt r3, [r2], #4
    strlt r3, [r0], #4
    blt copy_data
    
    /* 3. Initializare sectiune .bss cu zero */
    ldr r0, =_sbss
    ldr r1, =_ebss
    mov r2, #0
zero_bss:
    cmp r0, r1
    itt lt
    strlt r2, [r0], #4
    blt zero_bss

    /* 4. Salt la functia main */
    bl main
    
    /* Bucla infinita daca main returneaza */
    b .