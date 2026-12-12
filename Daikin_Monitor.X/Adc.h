/*
 * File:   ADC.h
 * Author: LENOVO
 *
 * Lectura de AN0..AN3 (RA0..RA3) por bandera de tiempo.
 * SIN interrupcion del ADC y SIN trabajo del ADC dentro de las ISR.
 * PIC18F4520 @ 16 MHz.
 *
 * Flujo:
 *   ADC_Start()           : selecciona RA0 y lanza la conversion (una vez, en main).
 *   Clock_Interruptor()   : solo cuenta 50 ms y pone Flag_ADC = 1.
 *   ADC_Task() (while(1)) : si Flag_ADC -> toma el dato, lo guarda, pide el
 *                           siguiente canal. Al llenar ADC_MUESTRAS de los 4
 *                           canales filtra, actualiza ADC_Valor[] y reinicia.
 *
 *   Ciclo completo = 50 ms x 4 canales x 10 muestras = 2 s
 */

#ifndef ADC_H
#define	ADC_H

#ifdef	__cplusplus
extern "C" {
#endif

#include "Config.h"
#include <stdint.h>

#define ADC_CANALES       4       /* AN0..AN3 = RA0..RA3 */
#define ADC_MUESTRAS      10      /* muestras por canal (minimo 3) */
#define ADC_T_MUESTRA_MS  50      /* tiempo entre lecturas */
#define ADC_TICK_MS       10      /* periodo de Clock_Interruptor() */
#define ADC_VREF          5.0f    /* referencia = VDD */
#define ADC_MAX           1023.0f /* 10 bits */

/* Ticks de 10 ms que cuenta Clock_Interruptor antes de levantar Flag_ADC */
#define ADC_TICKS (ADC_T_MUESTRA_MS / ADC_TICK_MS)   /* 5 ticks = 50 ms */

#if ADC_MUESTRAS < 3
#error "ADC_MUESTRAS debe ser >= 3 (el filtro descarta el minimo y el maximo)"
#endif
#if ADC_TICKS < 1
#error "ADC_T_MUESTRA_MS debe ser >= ADC_TICK_MS"
#endif

/* 1 = pasaron 50 ms: hay que tomar el dato y pedir el siguiente.
 * La pone Clock_Interruptor(), la limpia ADC_Task(). */
extern volatile uint8_t Flag_ADC;

/* Buffers crudos: Buffer[canal][muestra] (solo los usa el programa principal) */
extern uint16_t ADC_Buffer[ADC_CANALES][ADC_MUESTRAS];

/* Resultado filtrado de cada canal, 0..1023 */
extern uint16_t ADC_Valor[ADC_CANALES];

/* 1 = hay valores filtrados nuevos (lo limpia el usuario) */
extern uint8_t ADC_Nuevo;

void     ADC_Init(void);
void     ADC_Start(void);            /* arranca la secuencia desde RA0 */
uint8_t  ADC_Task(void);             /* en el while(1); 1 = ADC_Valor[] actualizado */
uint16_t ADC_GetValor(uint8_t Canal);
float    ADC_GetVoltaje(uint8_t Canal);

#ifdef	__cplusplus
}
#endif

#endif	/* ADC_H */
