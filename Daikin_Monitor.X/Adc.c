#include "Adc.h"

volatile uint8_t Flag_ADC = 0;
uint16_t ADC_Buffer[ADC_CANALES][ADC_MUESTRAS];
uint16_t ADC_Valor[ADC_CANALES];
uint8_t  ADC_Nuevo = 0;

static uint8_t Canal_Actual = 0;
static uint8_t Muestra_Actual = 0;

/* =====================================================================
 *  CONFIGURACION (sin interrupcion del ADC)
 *
 *  Fosc = 16 MHz:
 *   - TAD = Fosc/32 = 2 us   (el PIC18F4520 pide TAD >= 0.7 us)
 *   - Adquisicion automatica = 6 TAD = 12 us
 *   - Conversion = 11 TAD = 22 us
 *  La conversion termina en ~34 us; se lee 50 ms despues, sobra tiempo.
 * ===================================================================== */
void ADC_Init(void) {
    /* RA0..RA3 como entradas */
    TRISAbits.TRISA0 = 1;
    TRISAbits.TRISA1 = 1;
    TRISAbits.TRISA2 = 1;
    TRISAbits.TRISA3 = 1;

    /* ADCON1: Vref+ = VDD, Vref- = VSS, AN0..AN3 analogicos, resto digital */
    ADCON1bits.VCFG1 = 0;
    ADCON1bits.VCFG0 = 0;
    ADCON1bits.PCFG = 0b1011;

    /* ADCON2: justificado a la derecha, 6 TAD de adquisicion, Fosc/32 */
    ADCON2bits.ADFM = 1;
    ADCON2bits.ACQT = 0b011;    /* 6 TAD */
    ADCON2bits.ADCS = 0b010;    /* Fosc/32 */

    /* ADCON0: canal AN0, modulo encendido */
    ADCON0bits.CHS = 0;
    ADCON0bits.ADON = 1;

    /* SIN interrupcion del ADC */
    PIE1bits.ADIE = 0;
    PIR1bits.ADIF = 0;

    Flag_ADC = 0;
    ADC_Nuevo = 0;
    for (uint8_t c = 0; c < ADC_CANALES; c++) ADC_Valor[c] = 0;
}

/* Arranca la secuencia: selecciona RA0 y lanza la primera conversion. */
void ADC_Start(void) {
    Canal_Actual = 0;
    Muestra_Actual = 0;
    ADCON0bits.CHS = 0;
    ADCON0bits.GO = 1;          /* adquisicion (6 TAD) + conversion */
}

/* =====================================================================
 *  FILTRO
 *
 *  Media recortada: se suman las N muestras, se descartan la mayor y la
 *  menor (picos de ruido) y se promedian las N-2 restantes con redondeo.
 * ===================================================================== */
static uint16_t ADC_Filtrar(uint16_t *Datos) {
    uint32_t Suma = 0;
    uint16_t Min = 0xFFFF, Max = 0;

    for (uint8_t i = 0; i < ADC_MUESTRAS; i++) {
        uint16_t d = Datos[i];
        Suma += d;
        if (d < Min) Min = d;
        if (d > Max) Max = d;
    }
    Suma -= (uint32_t)Min + Max;
    return (uint16_t)((Suma + (ADC_MUESTRAS - 2) / 2) / (ADC_MUESTRAS - 2));
}

/* =====================================================================
 *  TAREA (en el while(1), fuera de las interrupciones)
 *
 *  Cuando Flag_ADC = 1 (pasaron 50 ms):
 *   1) toma el dato del canal actual
 *   2) pasa al siguiente canal y pide nueva lectura
 *   3) si se llenaron los buffers: filtra los 4 canales y reinicia
 *  Devuelve 1 solo cuando ADC_Valor[] se actualizo (cada 2 s).
 * ===================================================================== */
uint8_t ADC_Task(void) {
    if (!Flag_ADC) return 0;
    Flag_ADC = 0;

    if (ADCON0bits.GO) return 0;            /* (no deberia pasar) aun convirtiendo */

    /* 1) Tomar el dato */
    ADC_Buffer[Canal_Actual][Muestra_Actual] =
        ((uint16_t)ADRESH << 8) | ADRESL;

    /* 2) Siguiente canal; al pasar RA3 -> RA0 avanza la muestra */
    Canal_Actual++;
    if (Canal_Actual >= ADC_CANALES) {
        Canal_Actual = 0;
        Muestra_Actual++;
    }

    /* 3) Buffers llenos: filtrar y empezar de nuevo */
    if (Muestra_Actual >= ADC_MUESTRAS) {
        for (uint8_t c = 0; c < ADC_CANALES; c++) {
            ADC_Valor[c] = ADC_Filtrar(ADC_Buffer[c]);
        }
        ADC_Nuevo = 1;
        ADC_Start();            /* RA0 de nuevo */
        return 1;
    }

    /* Pedir la lectura del siguiente canal */
    ADCON0bits.CHS = Canal_Actual;
    ADCON0bits.GO = 1;
    return 0;
}

uint16_t ADC_GetValor(uint8_t Canal) {
    if (Canal >= ADC_CANALES) return 0;
    return ADC_Valor[Canal];
}

float ADC_GetVoltaje(uint8_t Canal) {
    return (float)ADC_GetValor(Canal) * (ADC_VREF / ADC_MAX);
}