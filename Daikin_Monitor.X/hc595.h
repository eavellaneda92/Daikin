/* 
 * File:   hc595.h
 * Author: LENOVO
 *
 * Created on 11 de noviembre de 2026, 10:29 AM
 */

#ifndef HC595_H
#define	HC595_H

#ifdef	__cplusplus
extern "C" {
#endif

#include "Config.h"

#define SH595 LATEbits.LATE0
#define DS595 LATEbits.LATE1
#define ST595 LATEbits.LATE2
#define MR595 LATDbits.LATD7

#define LED595_CLEAR 0b0000
#define LED595_SUM 0b0001
#define LED595_RET 0b0010
#define LED595_DEFR 0b0100
#define LED595_RANG 0b1001

    /* LEDs del 595 (nibble alto). Lo escribe el programa principal con
     * HC595_Leds(); la interrupcion del display lo envia en cada refresco. */
    extern volatile unsigned char Leds_595;

    void HC595_Init(void);
    void HC595_Leds(unsigned char Valor);           /* desde el main */
    void HC595_Send(unsigned char Segmentos,        /* SOLO desde la ISR */
                    unsigned char Digito);

#ifdef	__cplusplus
}
#endif

#endif	/* HC595_H */
