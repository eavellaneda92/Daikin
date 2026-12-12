#include "hc595.h"

volatile unsigned char Leds_595 = 0;

void HC595_Init(void) {
    TRISEbits.TRISE0 = 0;
    TRISEbits.TRISE1 = 0;
    TRISEbits.TRISE2 = 0;
    TRISDbits.TRISD7 = 0;
    ST595 = 0;
    SH595 = 0;
    DS595 = 0;
    MR595 = 0;
    __delay_us(5);
    MR595 = 1;                  /* MR borro el registro: salidas en 0 */
    ST595 = 1;
}

/* LEDs indicadores (4 bits). Escritura de 1 byte: segura frente a la ISR */
void HC595_Leds(unsigned char Valor) {
    Leds_595 = Valor & 0x0F;
}

/* Envia 8 bits, MSB primero (sin desplazamientos variables: rapido) */
static void HC595_Byte(unsigned char Dato) {
    for (unsigned char i = 0; i < 8; i++) {
        SH595 = 0;
        DS595 = (Dato & 0x80) ? 1 : 0;
        Dato <<= 1;
        SH595 = 1;
    }
}

/*
 * Arma y envia los 16 bits al 595 (mismo orden que antes):
 *   bits 15..12 = LEDs   bits 11..8 = digito   bits 7..0 = segmentos
 * Llamar SOLO desde la interrupcion del display.
 */
void HC595_Send(unsigned char Segmentos, unsigned char Digito) {
    ST595 = 0;
    HC595_Byte((unsigned char)((Leds_595 << 4) | (Digito & 0x0F)));
    HC595_Byte(Segmentos);
    ST595 = 1;                  /* latch: salidas actualizadas */
}