/*
 * File:   Uart.h
 * Author: LENOVO
 *
 * EUSART del PIC18F4520 (TX = RC6, RX = RC7), 8N1.
 * Recepcion y transmision por interrupcion de ALTA prioridad
 * con buffers circulares.
 *
 * Uso basico:
 *   Uart_Init(9600);                 // antes de habilitar GIE
 *   Uart_WriteString("Hola\r\n");
 *   if (Flag_Uart) { n = Uart_GetCommand(buf, sizeof(buf)); ... }
 *
 * En la ISR de alta prioridad:
 *   void __interrupt(high_priority) isr_alta(void){ Uart_ISR(); }
 */

#ifndef UART_H
#define	UART_H

#ifdef	__cplusplus
extern "C" {
#endif

#include "Config.h"
#include <stdint.h>

/* Tamano de buffers: DEBE ser potencia de 2 (8, 16, 32, 64, 128) */
#define UART_TX_BUFFER_SIZE 64
#define UART_RX_BUFFER_SIZE 64

/* Error de baudios maximo aceptado (en milesimas). 30 = 3.0 % */
#define UART_MAX_ERROR_PERMIL 30

/* ---------- Fin de comando por silencio en la linea (Timer1) ----------
 * El Timer1 arranca con el primer byte recibido y se reinicia con cada byte
 * nuevo. Si pasan UART_TIMEOUT_MS sin recibir nada, se desborda: se apaga el
 * timer y Flag_Uart = 1 (comando completo en el buffer, listo para procesar).
 */
#define UART_TIMEOUT_MS 50

/* Ticks de Timer1 (Fosc/4) y prescaler elegido automaticamente */
#define UART_T1_TICKS ((uint32_t)(_XTAL_FREQ / 4UL / 1000UL) * UART_TIMEOUT_MS)
#if   ((_XTAL_FREQ / 4 / 1000) * UART_TIMEOUT_MS) <= 65536
  #define UART_T1_PS     0b00   /* 1:1 */
  #define UART_T1_COUNT  (UART_T1_TICKS)
#elif ((_XTAL_FREQ / 4 / 1000) * UART_TIMEOUT_MS) <= 131072
  #define UART_T1_PS     0b01   /* 1:2 */
  #define UART_T1_COUNT  (UART_T1_TICKS / 2UL)
#elif ((_XTAL_FREQ / 4 / 1000) * UART_TIMEOUT_MS) <= 262144
  #define UART_T1_PS     0b10   /* 1:4 */
  #define UART_T1_COUNT  (UART_T1_TICKS / 4UL)
#elif ((_XTAL_FREQ / 4 / 1000) * UART_TIMEOUT_MS) <= 524288
  #define UART_T1_PS     0b11   /* 1:8 */
  #define UART_T1_COUNT  (UART_T1_TICKS / 8UL)
#else
  #error "UART_TIMEOUT_MS demasiado grande para Timer1 con este cristal"
#endif
#define UART_T1_PRELOAD ((uint16_t)(65536UL - UART_T1_COUNT))

/* 1 = llego un comando completo (silencio de UART_TIMEOUT_MS). Lo limpia
 * Uart_GetCommand(), o el usuario si lee el buffer por su cuenta. */
extern volatile uint8_t Flag_Uart;

/* Codigos de retorno de Uart_Init / Uart_SetBaud */
#define UART_OK          0
#define UART_ERR_BAUD    1   /* Baud = 0 o fuera de rango del generador */
#define UART_ERR_PRECISION 2 /* Configurado, pero error > UART_MAX_ERROR_PERMIL */

/* Contadores de diagnostico (se incrementan en la ISR) */
extern volatile uint8_t Uart_ErrOverrun;   /* OERR del hardware */
extern volatile uint8_t Uart_ErrFrame;     /* FERR (baud incorrecto / ruido) */
extern volatile uint8_t Uart_ErrRxFull;    /* Bytes perdidos: buffer RX lleno */

/* ---------- Configuracion ---------- */
uint8_t  Uart_Init(uint32_t Baud);      /* Pines, prioridades e interrupciones */
uint8_t  Uart_SetBaud(uint32_t Baud);   /* Cambia baud en caliente */
uint32_t Uart_GetBaudReal(void);        /* Baud real obtenido con el cristal */
int16_t  Uart_GetBaudError(void);       /* Error en milesimas (+/-) */

/* ---------- Interrupcion ---------- */
void Uart_ISR(void);                    /* Llamar desde isr_alta */

/* ---------- Escritura (no bloquean salvo buffer lleno) ---------- */
void Uart_WriteByte(uint8_t Dato);
void Uart_WriteBuffer(const uint8_t *Datos, uint8_t Largo);
void Uart_WriteString(const char *Texto);
void Uart_WriteLine(const char *Texto);           /* Agrega "\r\n" */
void Uart_WriteUInt(uint16_t Valor);
void Uart_WriteULong(uint32_t Valor);
void Uart_WriteInt(int16_t Valor);
void Uart_WriteHex(uint8_t Valor);                /* "3F" */
void Uart_WriteFloat(float Valor, uint8_t Decimales); /* 0..4 decimales */
uint8_t Uart_TxBusy(void);                        /* 1 = aun transmitiendo */
void Uart_Flush(void);                            /* Espera fin de TX */

/* ---------- Lectura ---------- */
uint8_t Uart_Available(void);                     /* Bytes en buffer RX */
uint8_t Uart_Read(void);                          /* 0 si no hay datos */
uint8_t Uart_ReadLine(char *Destino, uint8_t Max);/* 1 = linea completa */
uint8_t Uart_GetCommand(uint8_t *Destino, uint8_t Max); /* copia el comando, limpia Flag_Uart, devuelve largo */
void    Uart_ClearRx(void);

#ifdef	__cplusplus
}
#endif

#endif	/* UART_H */
