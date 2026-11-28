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
#define T_ON_SEG 10000   // 10 ms encendido por digito
#define T_OFF_SEG 1000   // 1 ms apagado entre digitos   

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
        0b01011011,
        0b01001111,
        0b00001111,
        0b10000000
    };

    unsigned char D_DEFROST[4] = {
        0b00111101,
        0b01001111,
        0b01000111,
        0b00000111
    };
    
    unsigned char D_Negativo = 0b01000000;
    unsigned char D_Clear = 0b00000000;

    unsigned char Show_Display[4];

    unsigned char Display_Vector = 0;
    unsigned char Flag_Display = 0;


    void Display_Print(void);
    void Display_Upload(float Valor);
    void Display_Init(void);
    void Display_Write(char Indicador);
    void Display_Duration(unsigned int Ton);

#ifdef	__cplusplus
}
#endif

#endif	/* DISPLAY_H */

