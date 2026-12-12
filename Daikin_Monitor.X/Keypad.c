#include "Keypad.h"
#include "Reefer.h"

/*
 * ANTIRREBOTE SIN DELAY (por temporizador), igual para las 10 teclas:
 *
 *  1) Keypad_Get():  tecla presionada y libre -> K_Flag = 1, K_Tiempo = 0
 *  2) Keypad_Tick10ms(): mientras K_Flag = 1, K_Tiempo++ cada 10 ms
 *  3) Keypad_Push(): pasados K_T_REBOTE (30 ms):
 *        - sigue presionada -> K_Pulso = 1 (pulsacion real confirmada)
 *        - ya se solto      -> si hubo K_Pulso: K_Press_Ok = 1 (accion)
 *                              se libera la tecla (K_Flag = 0)
 *     Un pico de ruido < 30 ms nunca llega a K_Pulso: se descarta.
 *  4) K_Press_Ok -> Keypad_Accion(tecla): una sola vez por pulsacion,
 *     al soltar la tecla.
 *
 *  UP y DOWN son de AUTO-REPETICION: actuan al confirmar la pulsacion
 *  (no al soltar) y, si se mantienen, repiten: primero a los 500 ms,
 *  luego cada 200 ms y despues de 10 repeticiones cada 50 ms.
 *
 *  ENTER tiene PULSACION LARGA:
 *   - mantenida >= 3 s -> Keypad_Accion_Larga() en ese momento
 *   - soltada antes de 2 s -> Keypad_Accion() (pulsacion corta)
 *   - soltada entre 2 y 3 s -> nada (margen de seguridad)
 *  POWER: solo pulsacion larga (2 s); un toque corto no hace nada.
 */

static unsigned int  K_Tiempo[K_TECLAS];       /* x10 ms (16 bits: hasta 655 s) */
static unsigned char K_Flag[K_TECLAS];
static unsigned char K_Pulso[K_TECLAS];
static unsigned char K_Press_Ok[K_TECLAS];
static unsigned char K_Rep[K_TECLAS];          /* repeticiones (UP/DOWN) */
static unsigned char K_Largo[K_TECLAS];        /* 1 = ya se ejecuto la accion larga */

/* Teclas que repiten mientras se mantienen presionadas */
static unsigned char Keypad_Repite(unsigned char i) {
    return (i == P_Up || i == P_Down);
}

/* Teclas con pulsacion larga / corta */
static unsigned char Keypad_TieneLargo(unsigned char i) {
    return (i == P_Enter || i == P_Power);
}

/* Tiempo de la pulsacion larga de cada tecla (x 10 ms) */
static unsigned int Keypad_T_Largo(unsigned char i) {
    if (i == P_Power) return K_T_POWER;     /* 2 s */
    return K_T_LARGO;                       /* 3 s */
}

void Keypad_Init(void) {
    TRISDbits.RD2 = 1;  //K_Enter
    TRISDbits.RD3 = 1;  //K_Down
    TRISDbits.RD1 = 1;  //K_Up
    TRISDbits.RD0 = 1;  //K_Select
    TRISCbits.RC2 = 1;  //K_Set (Display_Init lo habia dejado como salida)
    TRISCbits.RC1 = 1;  //K_Vista
    TRISCbits.RC0 = 1;  //K_Select2
    TRISDbits.RD4 = 1;  //K_Mode
    TRISAbits.RA4 = 1;  //K_Defrost
    TRISAbits.RA5 = 1;  //K_Power

    for (unsigned char i = 0; i < K_TECLAS; i++) {
        K_Tiempo[i] = 0;
        K_Flag[i] = 0;
        K_Pulso[i] = 0;
        K_Press_Ok[i] = 0;
        K_Rep[i] = 0;
        K_Largo[i] = 0;
    }
}

/* Lee el pin de la tecla i (cada una esta en un puerto distinto) */
static unsigned char Keypad_Leer(unsigned char i) {
    switch (i) {
        case P_Enter:   return K_Enter;
        case P_Down:    return K_Down;
        case P_Up:      return K_Up;
        case P_Select:  return K_Select;
        case P_Set:     return K_Set;
        case P_Vista:   return K_Vista;
        case P_Select2: return K_Select2;
        case P_Mode:    return K_Mode;
        case P_Defrost: return K_Defrost;
        case P_Power:   return K_Power;
        default:        return !K_PRESIONADO;
    }
}

/* Cada 10 ms (desde Clock_System): avanza el tiempo de las teclas en curso */
void Keypad_Tick10ms(void) {
    for (unsigned char i = 0; i < K_TECLAS; i++) {
        if (K_Flag[i] && K_Tiempo[i] < 65535) K_Tiempo[i]++;
    }
}

/* Detecta el inicio de una pulsacion */
void Keypad_Get(void) {
    for (unsigned char i = 0; i < K_TECLAS; i++) {
        if (K_Flag[i] == 0 && Keypad_Leer(i) == K_PRESIONADO) {
            K_Flag[i] = 1;
            K_Tiempo[i] = 0;
        }
    }
}

/* 1 = hay alguna tecla en curso (para el tiempo de inactividad) */
unsigned char Keypad_Activa(void) {
    for (unsigned char i = 0; i < K_TECLAS; i++) {
        if (K_Flag[i]) return 1;
    }
    return 0;
}

/* ---------------- ACCIONES DE PULSACION LARGA ---------------- */
static void Keypad_Accion_Larga(unsigned char Tecla) {
    switch (Tecla) {
        case P_Enter:
            Config_Enter_Largo();   //>= 3 s: aceptar y guardar setpoint
            break;
        case P_Power:
            Config_Tecla_Power();   //>= 2 s: encender / apagar (OFF)
            break;
        default:
            break;
    }
}

/* ---------------- ACCIONES DE CADA TECLA ---------------- */
static void Keypad_Accion(unsigned char Tecla) {
    switch (Tecla) {
        case P_Enter:
            Config_Enter_Corto();   //< 2 s: salir sin guardar
            break;
        case P_Down:
            Config_Tecla_Down();    //-0.1 (solo en modo setpoint)
            break;
        case P_Up:
            Config_Tecla_Up();      //+0.1 (solo en modo setpoint)
            break;
        case P_Select:
            break;
        case P_Set:
            Config_Tecla_Set();     //entrar al setpoint / guardar y salir
            break;
        case P_Vista:
            Config_Tecla_Vista();   //cambia C/F y redibuja al instante
            break;
        case P_Select2:
            break;
        case P_Mode:
            break;
        case P_Defrost:
            break;
        case P_Power:
            break;                  //toque corto: nada (ver Keypad_Accion_Larga)
        default:
            break;
    }
}

/* Valida (antirrebote) y ejecuta la accion de las teclas soltadas */
void Keypad_Push(void) {
    for (unsigned char i = 0; i < K_TECLAS; i++) {
        if (K_Flag[i] && K_Tiempo[i] >= K_T_REBOTE) {
            if (Keypad_Leer(i) == K_PRESIONADO) {
                if (K_Pulso[i] == 0) {
                    K_Pulso[i] = 1;             //pulsacion confirmada
                    if (Keypad_Repite(i)) {     //UP/DOWN: actuan ya
                        Keypad_Accion(i);
                        K_Rep[i] = 0;
                        K_Tiempo[i] = K_T_REBOTE;
                    }
                } else if (Keypad_Repite(i)) {
                    /* mantenida: repetir, cada vez mas rapido */
                    unsigned char Periodo;
                    if (K_Rep[i] == 0)                 Periodo = K_T_REP_1;
                    else if (K_Rep[i] < K_REP_ACELERA) Periodo = K_T_REP_LENTO;
                    else                               Periodo = K_T_REP_RAPIDO;
                    if (K_Tiempo[i] >= (unsigned int)(K_T_REBOTE + Periodo)) {
                        Keypad_Accion(i);
                        K_Tiempo[i] = K_T_REBOTE;
                        if (K_Rep[i] < 255) K_Rep[i]++;
                    }
                } else if (Keypad_TieneLargo(i) && K_Largo[i] == 0 &&
                           K_Tiempo[i] >= Keypad_T_Largo(i)) {
                    /* mantenida el tiempo largo: accion larga (una sola vez) */
                    K_Largo[i] = 1;
                    Keypad_Accion_Larga(i);
                }
            } else {
                if (K_Pulso[i] == 1) {
                    if (Keypad_TieneLargo(i)) {
                        /* corta solo si se solto antes de 2 s y no hubo larga */
                        if (K_Largo[i] == 0 && K_Tiempo[i] < K_T_CORTO)
                            K_Press_Ok[i] = 1;
                    } else if (!Keypad_Repite(i)) {
                        K_Press_Ok[i] = 1;      //se solto: accion
                    }
                    K_Pulso[i] = 0;
                }
                K_Flag[i] = 0;                  //tecla libre otra vez
                K_Tiempo[i] = 0;
                K_Rep[i] = 0;
                K_Largo[i] = 0;
            }
        }

        /*CUANDO YA ESTAN VALIDADOS*/
        if (K_Press_Ok[i]) {
            K_Press_Ok[i] = 0;
            Keypad_Accion(i);
        }
    }
}