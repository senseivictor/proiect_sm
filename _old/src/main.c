#include <stdint.h>

/* 1. Definirea funcțiilor dummy necesare pentru fișierele oficiale ST */
void SystemInit(void)
{
    // Configurarea ceasului sistemului (opțional)
}

void NMI_Handler(void)
{
    while (1)
        ;
}
void HardFault_Handler(void)
{
    while (1)
        ;
}

/* 2. Simboluri externe definite în Linker Script (STM32G474RETX_FLASH.ld) */
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;

/* 3. Funcția de inițializare a memoriei (RAM) */
void init_ram(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    /* Copierea secțiunii .data din FLASH în RAM */
    while (dst < &_edata)
    {
        *dst++ = *src++;
    }

    /* Inițializarea secțiunii .bss cu zero */
    for (dst = &_sbss; dst < &_ebss; dst++)
    {
        *dst = 0;
    }
}

int main(void)
{
    /* Inițializăm memoria înainte de a executa orice alt cod */
    init_ram();

    /* --- LOGICA PROIECTULUI TĂU --- */

    // Activare ceasuri periferice (GPIOA, USART2)
    *(volatile uint32_t *)(0x4002104C) |= 0x1;
    *(volatile uint32_t *)(0x40021058) |= (1 << 17);

    // Configurare pini PA2 (TX), PA3 (RX) ca Alternate Function
    *(volatile uint32_t *)(0x48000000) &= ~0xF00;
    *(volatile uint32_t *)(0x48000000) |= 0xA00;

    // Setare AF7 pentru USART2 pe PA2 și PA3
    *(volatile uint32_t *)(0x48000020) &= ~0xF000;
    *(volatile uint32_t *)(0x48000020) |= 0x7700;

    // Configurare UART (Baud 115200, PCLK=16MHz)
    *(volatile uint32_t *)(0x4000440C) = 139;
    *(volatile uint32_t *)(0x40004400) = 0xD; // TE, RE, UE

    while (1)
    {
        // Așteptare date primite (RXNE - Read Data Register Not Empty)
        while (!(*(volatile uint32_t *)(0x4000441C) & 0x20))
            ;
        uint16_t distanta = (uint16_t)(*(volatile uint32_t *)(0x40004424));

        // Calcul (procesare radar)
        uint16_t rezultat = (distanta < 200) ? (distanta * 90 / 200) : 90;

        // Așteptare pentru transmisie (TXE - Transmit Data Register Empty)
        while (!(*(volatile uint32_t *)(0x4000441C) & 0x80))
            ;
        *(volatile uint32_t *)(0x40004428) = rezultat;
    }
}