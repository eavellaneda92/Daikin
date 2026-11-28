#include "hc595.h"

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
    MR595 = 1;
    ST595 = 1;
}

void HC595_Display(unsigned char Valve) {
    Buffer_595 = Buffer_595 & 0xFF00;
    Buffer_595 = Buffer_595 | Valve;
}

void HC595_Ubicacion(unsigned char Valve) {
    Buffer_595 = Buffer_595 & 0xF0FF;
    Valve = Valve % 0xF;
    Buffer_595 = Buffer_595 | ((unsigned int)Valve << 8);
}

void HC595_Leds(unsigned char Valve) {
    Buffer_595 = Buffer_595 & 0x0FFF;
    Valve = Valve % 0xF;
    Buffer_595 = Buffer_595 | ((unsigned int)Valve << 12);
}

void HC595_Refresh(void) {
    ST595 = 0;
    for (int i = 15; i >= 0; i--) {
        SH595 = 0;
        DS595 = (Buffer_595 >> i) & 0x01;
        SH595 = 1;
    }
    ST595 = 1;
}
