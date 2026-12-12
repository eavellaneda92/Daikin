/*
 * File:   Main.c
 * Author: LENOVO
 *
 * Created on 9 de noviembre de 2026, 02:46 PM
 */


// CONFIG1H
#pragma config OSC = HS         // Cristal externo HS (4-25 MHz) -> 16 MHz
#pragma config FCMEN = OFF       // Si el cristal falla, pasa al oscilador interno
#pragma config IESO = OFF        // Arranca con INTOSC mientras el cristal estabiliza

// CONFIG2L
#pragma config PWRT = ON        // Power-up Timer: 65 ms para que se estabilice VDD
#pragma config BOREN = SBORDIS  // Brown-out por hardware
#pragma config BORV = 1         // BOR en ~4.3 V (el PIC18F4520 requiere 4.2 V min)

// CONFIG2H
#pragma config WDT = ON         // Watchdog activo
#pragma config WDTPS = 32768    // ~131 s (4 ms x 32768)

// CONFIG3H
#pragma config CCP2MX = PORTC   // CCP2 en RC1
#pragma config PBADEN = OFF     // RB0..RB4 digitales al reset
#pragma config LPT1OSC = OFF    // Timer1 en modo normal
#pragma config MCLRE = ON       // MCLR activo: necesita pull-up 10k a VDD

// CONFIG4L
#pragma config STVREN = ON      // Reset por desborde de pila
#pragma config LVP = OFF        // ** OFF: RB5 se usa como LED6, no como PGM **
#pragma config XINST = OFF      // Set extendido desactivado (obligatorio con XC8)
#pragma config DEBUG = OFF      // Sin depurador en RB6/RB7

// CONFIG5L / 5H
#pragma config CP0 = OFF, CP1 = OFF, CP2 = OFF, CP3 = OFF
#pragma config CPB = OFF, CPD = OFF

// CONFIG6L / 6H
#pragma config WRT0 = OFF, WRT1 = OFF, WRT2 = OFF, WRT3 = OFF
#pragma config WRTC = OFF, WRTB = OFF, WRTD = OFF

// CONFIG7L / 7H
#pragma config EBTR0 = OFF, EBTR1 = OFF, EBTR2 = OFF, EBTR3 = OFF
#pragma config EBTRB = OFF

#include "Config.h"
#include "Display.h"
#include "Control.h"
#include "hc595.h"
#include "Uart.h"
#include "Adc.h"
#include "NTC.h"
#include "Reefer.h"
#include "Keypad.h"

#define UART_BAUD 9600

uint8_t Rx_Comando[32];   //comando recibido (terminado en '\0')
uint8_t Rx_Largo = 0;

void __interrupt(high_priority) isr_alta(void){
    Uart_ISR();     //RX y TX del EUSART
}

void __interrupt(low_priority) isr_baja(void){
    if(INTCONbits.TMR0IF){
        INTCONbits.TMR0IF = 0;  //PRIMERO limpiar, luego atender (no perder el siguiente)
        Display_ISR();          //multiplexado del display
    }
    if(PIR1bits.TMR2IF){
        Clock_Interruptor();    //cada 10 ms (PR2 recarga solo, no hace falta TMR2 = x)
        PIR1bits.TMR2IF = 0;
    }
}

void main(void) {
    CMCON = 0x07;
    ADC_Init();            //RA0..RA3 analogicos, resto digital (configura ADCON1)
    ADC_Start();
    Display_Init();
    HC595_Init();
    Keypad_Init();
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

    
    Relay_Init();
    
    while (1) {
        Clock_System();
        Print_State();
        Config_Init();
        Keypad_Get();
        Keypad_Push();
        if(ADC_Task()){         //se lleno la secuencia: filtrar los 4 canales
            //ADC filtrado -> temperatura (NTC con pull-up de 2k a +5V)
            Reefer_Suministro = NTC_Temperatura(ADC_Valor[0]);   //RA0
            Reefer_Retorno    = NTC_Temperatura(ADC_Valor[1]);   //RA1
            Reefer_Evaporador = NTC_Temperatura(ADC_Valor[2]);   //RA2
            //Sensor abierto/en corto -> 999 / -999 -> el display muestra "OPEN"
        }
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