#include "NTC.h"

#define NTC_T_MIN   (-40)
#define NTC_PUNTOS  91          /* -40 .. +50 C, paso de 1 C */

/* Resistencia del NTC en ohm, desde -40 C hasta +50 C (tabla del fabricante).
 * const -> queda en FLASH, no ocupa RAM. */
static const uint16_t NTC_Tabla[NTC_PUNTOS] = {
    /* -40 */ 52810, 49850, 47070, 44460, 42020, 39720, 37560, 35530, 33630, 31830,
    /* -30 */ 30150, 28560, 27060, 25660, 24330, 23080, 21910, 20800, 19750, 18760,
    /* -20 */ 17830, 16950, 16120, 15330, 14590, 13880, 13220, 12590, 11990, 11430,
    /* -10 */ 10890, 10390,  9909,  9454,  9023,  8614,  8226,  7857,  7508,  7176,
    /*   0 */  6860,  6560,  6275,  6004,  5747,  5501,  5268,  5046,  4834,  4633,
    /* +10 */  4441,  4258,  4083,  3917,  3758,  3607,  3463,  3325,  3193,  3068,
    /* +20 */  2948,  2833,  2724,  2619,  2519,  2423,  2331,  2244,  2160,  2080,
    /* +30 */  2003,  1929,  1859,  1791,  1727,  1665,  1605,  1548,  1493,  1441,
    /* +40 */  1390,  1342,  1296,  1251,  1208,  1167,  1128,  1090,  1054,  1018,
    /* +50 */   985
};

/*
 * 1) Detecta sensor abierto / en corto.
 * 2) Calcula la resistencia del NTC.
 * 3) Busca en la tabla (busqueda binaria) el tramo de 1 C que la contiene.
 * 4) Interpola linealmente dentro del tramo -> resolucion de decimas.
 * Fuera de la tabla se limita a -40 / +50 C.
 */
float NTC_Temperatura(uint16_t Adc) {
    uint32_t R;
    uint8_t  Bajo, Alto, Medio;
    uint16_t R_alta, R_baja;

    if (Adc >= NTC_ADC_ABIERTO) return NTC_ABIERTO;
    if (Adc <= NTC_ADC_CORTO)   return NTC_CORTO;

    /* Rntc = Rpull * ADC / (1024 - ADC), con redondeo */
    R = (NTC_R_PULLUP * (uint32_t)Adc + (1024UL - Adc) / 2UL) / (1024UL - Adc);

    if (R >= NTC_Tabla[0])              return (float)NTC_T_MIN;
    if (R <= NTC_Tabla[NTC_PUNTOS - 1]) return (float)(NTC_T_MIN + NTC_PUNTOS - 1);

    /* La tabla es decreciente: buscar i tal que Tabla[i] >= R > Tabla[i+1] */
    Bajo = 0;
    Alto = NTC_PUNTOS - 1;
    while ((uint8_t)(Alto - Bajo) > 1) {
        Medio = (uint8_t)((Bajo + Alto) / 2);
        if (R <= NTC_Tabla[Medio]) Bajo = Medio;
        else                       Alto = Medio;
    }

    R_alta = NTC_Tabla[Bajo];       /* temperatura menor */
    R_baja = NTC_Tabla[Alto];       /* temperatura mayor (= Bajo + 1) */

    return (float)(NTC_T_MIN + (int8_t)Bajo)
         + (float)(R_alta - (uint16_t)R) / (float)(R_alta - R_baja);
}
