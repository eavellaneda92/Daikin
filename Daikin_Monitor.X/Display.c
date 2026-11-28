#include "Display.h"
#include "hc595.h"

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

void Display_Duration(unsigned int Ton){
    Ton = 65535 - Ton;
    TMR0H = (Ton >> 8) & 0xFF;
    TMR0L = (Ton & 0xFF);
}

void Display_Print(void) {
    if(Flag_Display == 1){
        //DIGITO 1
        if(Display_Vector == 0){
            Display_Write(1);
            Display_Duration(T_ON_SEG);
            HC595_Ubicacion(0b0001);
            HC595_Refresh();
        }
        //REPOSO
        if(Display_Vector == 1){
            HC595_Display(D_Clear);
            HC595_Ubicacion(0b0000);
            HC595_Refresh();
            Display_Duration(T_OFF_SEG);
        }
        //DIGITO 2
        if(Display_Vector == 2){
            Display_Write(2);
            HC595_Ubicacion(0b0010);
            HC595_Refresh();
            Display_Duration(T_ON_SEG);
        }
        //REPOSO
        if(Display_Vector == 3){
            HC595_Ubicacion(0b0000);
            HC595_Display(D_Clear);
            HC595_Refresh();
            Display_Duration(T_OFF_SEG);
        }
        //DIGITO 2
        if(Display_Vector == 4){
            Display_Write(3);
            HC595_Ubicacion(0b0100);
            HC595_Refresh();
            Display_Duration(T_ON_SEG);
        }
        //REPOSO
        if(Display_Vector == 5){
            HC595_Display(D_Clear);
            HC595_Ubicacion(0b0000);
            HC595_Refresh();
            Display_Duration(T_OFF_SEG);
        }
        //DIGITO 2
        if(Display_Vector == 6){
            Display_Write(4);
            HC595_Ubicacion(0b1000);
            HC595_Refresh();
            Display_Duration(T_ON_SEG);
        }
        //REPOSO
        if(Display_Vector == 7){
            HC595_Display(D_Clear);
            HC595_Ubicacion(0b0000);
            HC595_Refresh();
            Display_Duration(T_OFF_SEG);
        }
        Display_Vector++;
        if(Display_Vector >= 8) Display_Vector = 0;
        Flag_Display = 0;
    }
}

void Display_Write(char Indicador){
    HC595_Display(Show_Display[Indicador - 1]);
    HC595_Refresh();
}

void Display_Upload(float Valor){
    if(Valor >= -99 && Valor <= 99){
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