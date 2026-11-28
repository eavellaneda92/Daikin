/*
 * File:   Main.c
 * Author: LENOVO
 *
 * Created on 9 de noviembre de 2026, 02:46 PM
 */


#include "Config.h"
#include "Display.h"
#include "Control.h"
#include "hc595.h"
#include "Uart.h"

#define UART_BAUD 9600

uint8_t Rx_Comando[32];   //comando recibido (terminado en '\0')
uint8_t Rx_Largo = 0;

void __interrupt(high_priority) isr_alta(void){
    Uart_ISR();     //RX y TX del EUSART
}

void __interrupt(low_priority) isr_baja(void){
    if(INTCONbits.TMR0IF){
        Flag_Display = 1;
        INTCONbits.TMR0IF = 0;
    }
    if(PIR1bits.TMR2IF){
        Clock_Interruptor();    //cada 10 ms (PR2 recarga solo, no hace falta TMR2 = x)
        PIR1bits.TMR2IF = 0;
    }
}

void main(void) {
    CMCON = 0x07;
    ADCON1bits.PCFG = 0x0F;
    Display_Init();
    HC595_Init();
    //Display_Upload(3.5);
    LED_Init();
    Clock_Init();
    /*INTERRUPCIONES*/
    RCONbits.IPEN = 1; //Prioridades
    INTCON2bits.TMR0IP = 0;//Display Baja prioridad
    IPR1bits.TMR2IP = 0;
    Uart_Init(UART_BAUD);  //Configura EUSART + RCIP/TXIP en alta prioridad
    INTCONbits.GIE = 1;    //GIEH: habilita alta prioridad
    INTCONbits.PEIE = 1;   //GIEL: habilita baja prioridad
    State_Proceso = 2;

    Uart_WriteLine("Daikin Monitor listo");
    Uart_WriteString("Baud real: ");
    Uart_WriteULong(Uart_GetBaudReal());
    Uart_WriteString("  error: ");
    Uart_WriteInt(Uart_GetBaudError());
    Uart_WriteLine(" /1000");
    
    while (1) {
        Display_Print();
        Clock_System();
        Print_State();
        //Comando completo: pasaron 50 ms sin recibir datos
        if(Flag_Uart){
            Rx_Largo = Uart_GetCommand(Rx_Comando, sizeof(Rx_Comando)); //limpia Flag_Uart
            //Procesar Rx_Comando[0..Rx_Largo-1] aqui. Ejemplo: eco
            Uart_WriteString("RX(");
            Uart_WriteUInt(Rx_Largo);
            Uart_WriteString("): ");
            Uart_WriteBuffer(Rx_Comando, Rx_Largo);
            Uart_WriteLine("");
        }
        CLRWDT();
    }
}
