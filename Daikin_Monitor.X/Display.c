#include "Display.h"
#include "hc595.h"
#include "Reefer.h"

void Display_Init(void) {
    //CONFIGURA SALIDAS
    /*CONFIGURACION DE PINES*/
    TRISCbits.RC0 = 0;
    TRISCbits.RC1 = 0;
    TRISCbits.RC2 = 0;
    TRISCbits.RC3 = 0;
    //SEGMENTOS
    TRISD = 0x00;
    
    //CONFIGURA TIMER
    T0CONbits.T08BIT = 0; //16bits
    T0CONbits.T0CS = 0; //Clock interno
    T0CONbits.PSA = 0;      //Usa prescaler
    T0CONbits.T0PS = 0b001; //1:4 -> Fcy 4 MHz / 4 = 1 MHz -> 1 tick = 1 us
    INTCONbits.TMR0IE = 1;
    INTCONbits.TMR0IF = 0;
    T0CONbits.TMR0ON = 1;
}

static void Display_Duration(unsigned int Ton){
    Ton = 65535 - Ton;
    TMR0H = (Ton >> 8) & 0xFF;      //primero H (se carga al escribir L)
    TMR0L = (Ton & 0xFF);
}

/*
 * Multiplexado completo dentro de la interrupcion del Timer0.
 * 8 pasos: D1, reposo, D2, reposo, D3, reposo, D4, reposo.
 * El timer se recarga al inicio para que el tiempo no dependa de lo
 * que tarde el envio al 595 ni de lo que haga el while(1).
 */
void Display_ISR(void) {
    static unsigned char Paso = 0;

    if (Paso & 0x01) {
        /* REPOSO: apaga digito y segmentos */
        Display_Duration(T_OFF_SEG);
        HC595_Send(D_Clear, 0b0000);
    } else {
        /* DIGITO (Paso/2): segmentos + habilitacion en un solo envio */
        unsigned char d = Paso >> 1;
        Display_Duration(T_ON_SEG);     //recargar PRIMERO: tiempo exacto
        HC595_Send(Show_Display[d], (unsigned char)(1 << d));
    }
    Paso = (Paso + 1) & 0x07;
}

void Display_Upload(float Valor){
    if(Valor >= -99 && Valor <= 99){
        if(Reefer_Celcius == 0){
            Valor = Valor * 9 / 5 + 32;
        } 
        float Aux = Valor * 10;
        if(Aux < 0) Aux = -Aux;
        unsigned int VAux = (unsigned int)Aux;
        Show_Display[3] = D_Numero[(VAux % 10)];
        Show_Display[2] = D_Numero[((VAux / 10) % 10)] | 0b10000000;
        if(VAux / 100 == 0){
            if(Valor < 0) Show_Display[1] = D_Negativo;
            else Show_Display[1] = D_Clear;
            Show_Display[0] = D_Clear;
        }else{
            Show_Display[1] = D_Numero[(VAux / 100)];
            if(Valor < 0) Show_Display[0] = D_Negativo;
            else Show_Display[0] = D_Clear;
        }
    }
    else{
        Show_Display[0] = D_OPEN[0];
        Show_Display[1] = D_OPEN[1];
        Show_Display[2] = D_OPEN[2];
        Show_Display[3] = D_OPEN[3];
    }
}