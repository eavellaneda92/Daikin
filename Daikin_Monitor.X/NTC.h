/*
 * File:   NTC.h
 * Author: LENOVO
 *
 * Conversion de lectura ADC a temperatura para termistor NTC (tabla del
 * fabricante -40..+50 C) en divisor:
 *
 *      +5V
 *       |
 *     [2k]  R pull-up
 *       |
 *       +-------> RAx (ADC)
 *       |
 *     [NTC]
 *       |
 *      GND
 *
 *   ADC = 1024 * Rntc / (Rntc + Rpull)   ->   Rntc = Rpull * ADC / (1024 - ADC)
 *   Como el ADC usa VDD como referencia, el resultado no depende del valor
 *   exacto de los 5 V (medicion ratiometrica).
 */

#ifndef NTC_H
#define	NTC_H

#ifdef	__cplusplus
extern "C" {
#endif

#include <stdint.h>

#define NTC_R_PULLUP    2000UL   /* ohm, resistencia a +5V */

/* Deteccion de falla del sensor (en cuentas ADC) */
#define NTC_ADC_ABIERTO 1015     /* >= : sensor desconectado (R > ~225k) */
#define NTC_ADC_CORTO   50       /* <= : sensor en corto     (R < ~105 ohm) */

/* Valores devueltos en falla. Estan fuera de -99..99, asi Display_Upload()
 * muestra "OPEN" automaticamente. */
#define NTC_ABIERTO     999.0f
#define NTC_CORTO      -999.0f
#define NTC_FALLA(t)   ((t) > 500.0f || (t) < -500.0f)

float NTC_Temperatura(uint16_t Adc);   /* ADC 0..1023 -> grados C */

#ifdef	__cplusplus
}
#endif

#endif	/* NTC_H */

