/* 
 * File:   Display.h
 * Author: LENOVO
 *
 * Created on 9 de noviembre de 2026, 03:03 PM
 */

#ifndef DISPLAY_H
#define	DISPLAY_H

#ifdef	__cplusplus
extern "C" {
#endif
#include "Config.h"

    /* Tiempos en us: Timer0 con prescaler 1:4 a 16 MHz -> 1 tick = 1 us */
    /* 4 x (925 + 100) us = 4.1 ms -> ~244 Hz de refresco */
#define T_ON_SEG 925     // us encendido por digito
#define T_OFF_SEG 100    // us apagado entre digitos (anti-ghosting)

    /* La ISR del display tarda ~60-80 us (envio de 16 bits al 595): ningun
     * tiempo puede ser menor, o el Timer0 se desborda antes de salir de ella */
#if (T_OFF_SEG < 100) || (T_ON_SEG < 100)
#error "T_ON_SEG y T_OFF_SEG deben ser >= 100 us"
#endif

#define D_A LATDbits.LATD0
#define D_B LATDbits.LATD1
#define D_C LATDbits.LATD2
#define D_D LATDbits.LATD3
#define D_E LATDbits.LATD4
#define D_F LATDbits.LATD5
#define D_G LATDbits.LATD6
#define D_DP LATDbits.LATD7

#define D_V1 LATCbits.LATC0
#define D_V2 LATCbits.LATC1
#define D_V3 LATCbits.LATC2
#define D_V4 LATCbits.LATC3

    /*MAPA DE NUMEROS*/
    unsigned char D_Numero[10] = {
        0b00111111, //0
        0b00000110, //1
        0b01011011, //2 
        0b01001111, //3 
        0b01100110, //4 
        0b01101101, //5
        0b01111101, //6
        0b00000111, //7
        0b01111111, //8
        0b01101111//9
    };

    unsigned char D_OPEN[4] = {
        0b00111111, //O
        0b01110011, //P
        0b01111001, //E
        0b00110111 //N
    };

    unsigned char D_INIT[8] = {
        0b00000110, //I
        0b00110111, //N
        0b00000110, //I
        0b00111001, //C
        0b00000110, //I
        0b00111111, //O
        0b00000000, //
        0b00000000// 
    };

    unsigned char D_CONFIG[4] = {
        0b01011011, //S
        0b01001111, //E
        0b00001111, //t
        0b10000000
    };

    unsigned char D_DEFROST[4] = {
        0b01011110, //d
        0b01111001, //E
        0b01110001, //F
        0b00110001 //R
    };

    unsigned char D_RUN[4] = {
        0b00000000, //
        0b00110001, //r
        0b00111110, //U
        0b00110111 //N
    };

    unsigned char D_SP[4] = {
        0b00000000, //
        0b00000000, //
        0b01101101, //S
        0b01110011 //P
    };
    
    unsigned char D_POWER_OFF[4] = {
        0b00000000, //
        0b00111111, //O
        0b01110001, //F
        0b01110001 //F
    };


    unsigned char D_Negativo = 0b01000000;
    unsigned char D_Clear = 0b00000000;

    /* Lo que se muestra en cada digito. Lo escribe el main, lo lee la ISR */
    volatile unsigned char Show_Display[4];

    void Display_Init(void);
    void Display_ISR(void); /* llamar en isr_baja con TMR0IF */
    void Display_Upload(float Valor); /* desde el main */

#ifdef	__cplusplus
}
#endif

#endif	/* DISPLAY_H */