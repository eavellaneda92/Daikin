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

    unsigned int Buffer_595 = 0x0000;

    void HC595_Init(void);
    void HC595_Display(unsigned char Valve);
    void HC595_Ubicacion(unsigned char Valve);
    void HC595_Leds(unsigned char Valve);
    void HC595_Refresh(void);

#ifdef	__cplusplus
}
#endif

#endif	/* HC595_H */

