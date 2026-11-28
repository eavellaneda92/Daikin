#include "Uart.h"

#if (UART_TX_BUFFER_SIZE & (UART_TX_BUFFER_SIZE - 1)) != 0
#error "UART_TX_BUFFER_SIZE debe ser potencia de 2"
#endif
#if (UART_RX_BUFFER_SIZE & (UART_RX_BUFFER_SIZE - 1)) != 0
#error "UART_RX_BUFFER_SIZE debe ser potencia de 2"
#endif

#define TX_MASK (UART_TX_BUFFER_SIZE - 1)
#define RX_MASK (UART_RX_BUFFER_SIZE - 1)

/* Buffers circulares. Indices de 8 bits => lectura/escritura atomica en PIC18 */
static volatile uint8_t Tx_Buf[UART_TX_BUFFER_SIZE];
static volatile uint8_t Tx_Head = 0;   /* escribe main   */
static volatile uint8_t Tx_Tail = 0;   /* consume la ISR */

static volatile uint8_t Rx_Buf[UART_RX_BUFFER_SIZE];
static volatile uint8_t Rx_Head = 0;   /* escribe la ISR */
static volatile uint8_t Rx_Tail = 0;   /* consume main   */

static uint32_t Baud_Real = 0;
static int16_t  Baud_Error = 0;
static uint8_t  Line_Idx = 0;

volatile uint8_t Uart_ErrOverrun = 0;
volatile uint8_t Uart_ErrFrame = 0;
volatile uint8_t Uart_ErrRxFull = 0;
volatile uint8_t Flag_Uart = 0;

/* Recarga y (re)arranca el Timer1 de fin de comando */
#define UART_TIMER_RESTART() do {                 \
        T1CONbits.TMR1ON = 0;                     \
        TMR1H = (uint8_t)(UART_T1_PRELOAD >> 8);  \
        TMR1L = (uint8_t)(UART_T1_PRELOAD & 0xFF);\
        PIR1bits.TMR1IF = 0;                      \
        T1CONbits.TMR1ON = 1;                     \
    } while (0)

/* Timer1 como temporizador de silencio: Fosc/4, sin oscilador externo
 * (RC0/RC1 siguen siendo los pines de digitos del display). */
static void Uart_TimerInit(void) {
    T1CONbits.TMR1ON = 0;
    T1CONbits.RD16 = 0;         /* escritura en 2 x 8 bits */
    T1CONbits.T1CKPS = UART_T1_PS;
    T1CONbits.T1OSCEN = 0;      /* oscilador de Timer1 apagado */
    T1CONbits.TMR1CS = 0;       /* reloj interno Fosc/4 */
    PIR1bits.TMR1IF = 0;
    IPR1bits.TMR1IP = 1;        /* ALTA prioridad, junto con la UART */
    PIE1bits.TMR1IE = 1;
    Flag_Uart = 0;
}

/* =====================================================================
 *  CONFIGURACION
 * ===================================================================== */

/*
 * Generador de baudios en modo 16 bits de alta velocidad (BRG16=1, BRGH=1):
 *   Baud = Fosc / (4 * (n + 1))   ->   n = Fosc / (4 * Baud) - 1
 * Es el modo con mejor resolucion del EUSART.
 */
uint8_t Uart_SetBaud(uint32_t Baud) {
    uint32_t Div;
    uint16_t n;
    int32_t  Err;

    if (Baud == 0) return UART_ERR_BAUD;

    /* Redondeo al entero mas cercano */
    Div = ((uint32_t)_XTAL_FREQ / 4UL + Baud / 2UL) / Baud;
    if (Div == 0 || Div > 65536UL) return UART_ERR_BAUD;
    n = (uint16_t)(Div - 1UL);

    /* Esperar a que termine lo que se este transmitiendo */
    Uart_Flush();

    RCSTAbits.CREN = 0;
    BAUDCONbits.BRG16 = 1;
    TXSTAbits.BRGH = 1;
    SPBRGH = (uint8_t)(n >> 8);
    SPBRG  = (uint8_t)(n & 0xFF);
    RCSTAbits.CREN = 1;

    Baud_Real = (uint32_t)_XTAL_FREQ / (4UL * ((uint32_t)n + 1UL));
    Err = (((int32_t)Baud_Real - (int32_t)Baud) * 1000L) / (int32_t)Baud;
    Baud_Error = (int16_t)Err;

    if (Err > UART_MAX_ERROR_PERMIL || Err < -UART_MAX_ERROR_PERMIL)
        return UART_ERR_PRECISION;
    return UART_OK;
}

uint8_t Uart_Init(uint32_t Baud) {
    uint8_t Estado;

    /* Pines: el datasheet pide TRISC<7:6> = 1 con SPEN = 1 */
    TRISCbits.TRISC6 = 1;
    TRISCbits.TRISC7 = 1;

    PIE1bits.RCIE = 0;
    PIE1bits.TXIE = 0;

    TXSTA = 0x00;
    RCSTA = 0x00;
    BAUDCON = 0x00;            /* Polaridad normal, sin auto-baud */

    Tx_Head = Tx_Tail = 0;
    Rx_Head = Rx_Tail = 0;
    Line_Idx = 0;

    RCSTAbits.SPEN = 1;        /* Habilita el puerto serie */
    TXSTAbits.SYNC = 0;        /* Asincrono */
    TXSTAbits.TX9 = 0;         /* 8 bits */
    RCSTAbits.RX9 = 0;

    Estado = Uart_SetBaud(Baud);   /* deja CREN = 1 */

    TXSTAbits.TXEN = 1;

    /* Limpia cualquier basura en el FIFO de RX */
    while (PIR1bits.RCIF) { volatile uint8_t d = RCREG; (void)d; }

    /* Interrupciones en ALTA prioridad */
    IPR1bits.RCIP = 1;
    IPR1bits.TXIP = 1;
    Uart_TimerInit();
    PIE1bits.RCIE = 1;
    /* TXIE se activa solo cuando hay datos para enviar */

    return Estado;
}

uint32_t Uart_GetBaudReal(void) { return Baud_Real; }
int16_t  Uart_GetBaudError(void) { return Baud_Error; }

/* =====================================================================
 *  INTERRUPCION (llamar desde isr_alta)
 * ===================================================================== */
void Uart_ISR(void) {
    /* ---- Recepcion ---- */
    while (PIR1bits.RCIF) {               /* el FIFO HW tiene 2 niveles */
        uint8_t Dato;
        uint8_t Next;

        if (RCSTAbits.FERR) Uart_ErrFrame++;
        Dato = RCREG;                     /* leer limpia FERR y RCIF */

        Next = (uint8_t)((Rx_Head + 1) & RX_MASK);
        if (Next != Rx_Tail) {
            Rx_Buf[Rx_Head] = Dato;
            Rx_Head = Next;
        } else {
            Uart_ErrRxFull++;             /* se descarta el byte */
        }
        UART_TIMER_RESTART();             /* 1er byte arranca, los demas reinician */
    }
    if (RCSTAbits.OERR) {                 /* Overrun: reiniciar receptor */
        RCSTAbits.CREN = 0;
        RCSTAbits.CREN = 1;
        Uart_ErrOverrun++;
    }

    /* ---- Fin de comando: 50 ms sin recibir nada ---- */
    if (PIE1bits.TMR1IE && PIR1bits.TMR1IF) {
        T1CONbits.TMR1ON = 0;             /* apaga el timer */
        PIR1bits.TMR1IF = 0;
        Flag_Uart = 1;                    /* comando listo para procesar */
    }

    /* ---- Transmision ---- */
    if (PIE1bits.TXIE && PIR1bits.TXIF) {
        if (Tx_Tail != Tx_Head) {
            TXREG = Tx_Buf[Tx_Tail];
            Tx_Tail = (uint8_t)((Tx_Tail + 1) & TX_MASK);
        }
        if (Tx_Tail == Tx_Head) {
            PIE1bits.TXIE = 0;            /* nada mas que enviar */
        }
    }
}

/* =====================================================================
 *  ESCRITURA
 * ===================================================================== */
void Uart_WriteByte(uint8_t Dato) {
    uint8_t Next = (uint8_t)((Tx_Head + 1) & TX_MASK);

    /* Buffer lleno: esperar a que la ISR libere espacio.
     * (requiere interrupciones globales habilitadas) */
    while (Next == Tx_Tail) {
        CLRWDT();
    }
    Tx_Buf[Tx_Head] = Dato;
    Tx_Head = Next;
    PIE1bits.TXIE = 1;                    /* dispara/continua la ISR de TX */
}

void Uart_WriteBuffer(const uint8_t *Datos, uint8_t Largo) {
    while (Largo--) Uart_WriteByte(*Datos++);
}

void Uart_WriteString(const char *Texto) {
    while (*Texto) Uart_WriteByte((uint8_t)*Texto++);
}

void Uart_WriteLine(const char *Texto) {
    Uart_WriteString(Texto);
    Uart_WriteByte('\r');
    Uart_WriteByte('\n');
}

void Uart_WriteULong(uint32_t Valor) {
    char Tmp[10];
    uint8_t i = 0;
    do {
        Tmp[i++] = (char)('0' + (Valor % 10));
        Valor /= 10;
    } while (Valor);
    while (i) Uart_WriteByte((uint8_t)Tmp[--i]);
}

void Uart_WriteUInt(uint16_t Valor) {
    char Tmp[5];
    uint8_t i = 0;
    do {
        Tmp[i++] = (char)('0' + (Valor % 10));
        Valor /= 10;
    } while (Valor);
    while (i) Uart_WriteByte((uint8_t)Tmp[--i]);
}

void Uart_WriteInt(int16_t Valor) {
    if (Valor < 0) {
        Uart_WriteByte('-');
        Uart_WriteUInt((uint16_t)(-(int32_t)Valor));
    } else {
        Uart_WriteUInt((uint16_t)Valor);
    }
}

void Uart_WriteHex(uint8_t Valor) {
    static const char Hex[] = "0123456789ABCDEF";
    Uart_WriteByte((uint8_t)Hex[Valor >> 4]);
    Uart_WriteByte((uint8_t)Hex[Valor & 0x0F]);
}

void Uart_WriteFloat(float Valor, uint8_t Decimales) {
    uint32_t Escala = 1;
    uint32_t Total, Entero, Frac;
    uint8_t i;

    if (Decimales > 4) Decimales = 4;
    for (i = 0; i < Decimales; i++) Escala *= 10;

    if (Valor < 0) {
        Uart_WriteByte('-');
        Valor = -Valor;
    }
    Total = (uint32_t)(Valor * (float)Escala + 0.5f);   /* redondeo */
    Entero = Total / Escala;
    Frac = Total % Escala;

    Uart_WriteULong(Entero);

    if (Decimales) {
        Uart_WriteByte('.');
        /* ceros a la izquierda de la parte decimal */
        for (Escala /= 10; Escala > 1 && Frac < Escala; Escala /= 10)
            Uart_WriteByte('0');
        Uart_WriteULong(Frac);
    }
}

uint8_t Uart_TxBusy(void) {
    /* Busy si queda algo en el buffer o el registro de desplazamiento no vacio */
    return (Tx_Head != Tx_Tail) || (TXSTAbits.TRMT == 0);
}

void Uart_Flush(void) {
    if (!RCSTAbits.SPEN) return;
    while (Uart_TxBusy()) {
        CLRWDT();
    }
}

/* Permite usar printf() de <stdio.h> si se desea (consume bastante FLASH) */
void putch(char c) {
    Uart_WriteByte((uint8_t)c);
}

/* =====================================================================
 *  LECTURA
 * ===================================================================== */
uint8_t Uart_Available(void) {
    return (uint8_t)((Rx_Head - Rx_Tail) & RX_MASK);
}

uint8_t Uart_Read(void) {
    uint8_t Dato;
    if (Rx_Head == Rx_Tail) return 0;
    Dato = Rx_Buf[Rx_Tail];
    Rx_Tail = (uint8_t)((Rx_Tail + 1) & RX_MASK);
    return Dato;
}

/*
 * No bloqueante. Ir llamandola en el while(1): acumula caracteres en
 * Destino y devuelve 1 cuando llega '\n' (o '\r'). La cadena queda
 * terminada en '\0' sin el fin de linea. Max incluye el '\0'.
 */
uint8_t Uart_ReadLine(char *Destino, uint8_t Max) {
    while (Uart_Available()) {
        char c = (char)Uart_Read();
        if (c == '\r' || c == '\n') {
            if (Line_Idx == 0) continue;          /* ignora lineas vacias / "\r\n" */
            Destino[Line_Idx] = '\0';
            Line_Idx = 0;
            return 1;
        }
        if (Line_Idx < (uint8_t)(Max - 1)) {
            Destino[Line_Idx++] = c;
        }
        /* si se excede, se descartan caracteres hasta el fin de linea */
    }
    return 0;
}

/*
 * Llamar cuando Flag_Uart == 1. Copia el comando recibido en Destino,
 * agrega '\0' al final (util si es texto), limpia Flag_Uart y devuelve
 * la cantidad de bytes copiados. Max incluye el '\0'.
 * Si el comando era mas largo que Max-1, el resto se descarta.
 */
uint8_t Uart_GetCommand(uint8_t *Destino, uint8_t Max) {
    uint8_t n, Largo = 0;

    Flag_Uart = 0;
    n = Uart_Available();             /* solo lo que llego antes del silencio */
    while (n--) {
        uint8_t d = Uart_Read();
        if (Largo < (uint8_t)(Max - 1)) Destino[Largo++] = d;
    }
    Destino[Largo] = '\0';
    return Largo;
}

void Uart_ClearRx(void) {
    PIE1bits.RCIE = 0;
    T1CONbits.TMR1ON = 0;
    PIR1bits.TMR1IF = 0;
    Rx_Head = Rx_Tail = 0;
    Flag_Uart = 0;
    PIE1bits.RCIE = 1;
    Line_Idx = 0;
}
