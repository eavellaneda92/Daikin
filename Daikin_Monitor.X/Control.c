#include "Control.h"
#include "Display.h"
#include "Reefer.h"
#include "hc595.h"

void Clock_Init(void) {
    /* 10 ms exactos con Fcy = 4 MHz (cristal 16 MHz):
     * 4 MHz / 16 (pre) / 250 (PR2+1) / 10 (post) = 100 Hz */
    T2CONbits.T2CKPS = 0b10; //Prescaler 1:16
    T2CONbits.T2OUTPS = 9; //Postscaler 1:10
    PR2 = 249; //Periodo de 250 cuentas
    TMR2 = 0;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    T2CONbits.TMR2ON = 1;
}

void Clock_Interruptor(void) {
    Flag_10ms = 1;
    //Temporizador de 100ms
    cnt_100ms++;
    if (cnt_100ms >= 10) {
        Flag_100ms = 1;
        cnt_100ms = 0;
    }
    //Temporizador de 500ms
    cnt_500ms++;
    if (cnt_500ms >= 50) {
        Flag_500ms = 1;
        cnt_500ms = 0;
    }
    //Temporizador de 1000ms
    cnt_1000ms++;
    if (cnt_1000ms >= 100) {
        Flag_1000ms = 1;
        cnt_1000ms = 0;
    }
}

void Clock_System(void) {
    if (Flag_10ms) {
        //Acciones para 10ms

        Flag_10ms = 0;
    }
    if (Flag_100ms) {
        if (State_Proceso == INIT) T_Inicio++;
        if (State_Proceso == RUN) T_Run++;
        Flag_100ms = 0;
    }
    if (Flag_500ms) {
        //Acciones para 500ms

        Flag_500ms = 0;
    }
    if (Flag_1000ms) {
        //Acciones para 1000ms
        Rele_Test_Tiempo++;
        Flag_1000ms = 0;
    }
}

void LED_Init(void) {
    TRISCbits.RC4 = 0;
    TRISEbits.TRISE0 = 0;
    TRISEbits.TRISE1 = 0;
    TRISEbits.TRISE2 = 0;
    TRISBbits.TRISB4 = 0;
    TRISBbits.TRISB5 = 0;
    TRISBbits.TRISB6 = 0;
    TRISBbits.TRISB7 = 0;
    LED1 = 0;
    LED2 = 0;
    LED3 = 0;
    LED4 = 0;
    LED5 = 0;
    LED6 = 0;
    LED7 = 0;
    LED8 = 0;
}

void Print_State(void) {
    if (State_Proceso == INIT) {
        if (Old_State != State_Proceso) {
            char pos1 = V_Inicio;
            char pos2 = V_Inicio + 1;
            char pos3 = V_Inicio + 2;
            char pos4 = V_Inicio + 3;
            if (pos2 > 7) pos2 -= 8;
            if (pos3 > 7) pos3 -= 8;
            if (pos4 > 7) pos4 -= 8;
            Show_Display[0] = D_INIT[pos1];
            Show_Display[1] = D_INIT[pos2];
            Show_Display[2] = D_INIT[pos3];
            Show_Display[3] = D_INIT[pos4];
            Old_State = State_Proceso;
        }
        if (T_Inicio > 2) {
            V_Inicio++;
            Old_State = 100;
            if (V_Inicio > 7) V_Inicio = 0;
            T_Inicio = 0;
        }
    }
    if (State_Proceso == RUN) {
        if (Old_State != State_Proceso) {
            //IMPRIME SUMINISTRO
            if (V_Run == 0) {
                Display_Upload(Reefer_Suministro);
                HC595_Leds(LED595_SUM);
            }
            //IMPRIME RETIRNO
            if (V_Run == 1) {
                Display_Upload(Reefer_Retorno);
                HC595_Leds(LED595_RET);
            }
            //IMPRIME EVAPORADOR
            if (V_Run == 2) {
                Display_Upload(Reefer_Evaporador);
                HC595_Leds(LED595_DEFR);
            }
            Old_State = State_Proceso;
        }
        if (T_Run >= 10) {
            V_Run++;
            if (V_Run > 2) V_Run = 0;
            Old_State = 100;
            T_Run = 0;
        }
    }
}

void Relay_Init(void) {
    TRISBbits.TRISB5 = 0;
    TRISBbits.TRISB4 = 0;
    TRISBbits.TRISB3 = 0;
    TRISBbits.TRISB2 = 0;
    TRISBbits.TRISB1 = 0;
    TRISBbits.TRISB0 = 0;
    TRISDbits.TRISD6 = 0;
    TRISDbits.TRISD5 = 0;
    Set_Port_Rele(0);
}

void Set_Port_Rele(unsigned char Valor) {
    Valor = ~Valor;
    RELE1 = Valor & 0b1;
    RELE2 = (Valor >> 1) & 0b1;
    RELE3 = (Valor >> 2) & 0b1;
    RELE4 = (Valor >> 3) & 0b1;
    RELE5 = (Valor >> 4) & 0b1;
    RELE6 = (Valor >> 5) & 0b1;
    RELE7 = (Valor >> 6) & 0b1;
    RELE8 = (Valor >> 7) & 0b1;
}