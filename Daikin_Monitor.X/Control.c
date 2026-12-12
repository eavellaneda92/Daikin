#include "Control.h"
#include "Display.h"
#include "Reefer.h"
#include "hc595.h"
#include "Adc.h"
#include "Keypad.h"
#include "NTC.h"

void Clock_Init(void) {
    /* 10 ms exactos con Fcy = 4 MHz (cristal 16 MHz):
     * 4 MHz / 16 (pre) / 250 (PR2+1) / 10 (post) = 100 Hz */
    T2CONbits.T2CKPS = 0b10; //Prescaler 1:16
    T2CONbits.T2OUTPS = 9; //Postscaler 1:10
    PR2 = 249; //Periodo de 250 cuentas
    TMR2 = 0;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    T2CONbits.TMR2ON = 1;
}

static unsigned char cnt_adc = 0;

void Clock_Interruptor(void) {
    Flag_10ms = 1;
    //ADC_Tick10ms(); 
    //Temporizador de 100ms
    cnt_adc++;
    if (cnt_adc >= ADC_TICKS) {
        Flag_ADC = 1;
        cnt_adc = 0;
    }
    cnt_100ms++;
    if (cnt_100ms >= 10) {
        Flag_100ms = 1;
        cnt_100ms = 0;
    }
    //Temporizador de 500ms
    cnt_500ms++;
    if (cnt_500ms >= 50) {
        Flag_500ms = 1;
        cnt_500ms = 0;
    }
    //Temporizador de 1000ms
    cnt_1000ms++;
    if (cnt_1000ms >= 100) {
        Flag_1000ms = 1;
        cnt_1000ms = 0;
    }
}

void Clock_System(void) {
    if (Flag_10ms) {
        //Acciones para 10ms
        Keypad_Tick10ms();      //antirrebote del teclado
        Flag_10ms = 0;
    }
    if (Flag_100ms) {
        if (State_Proceso == INIT) T_Inicio++;
        if (State_Proceso == RUN) T_Run++;
        if (State_Proceso == CONFIG) Config_Tick100ms();
        Control_Task();         //control de reles (refrigeracion / defrost)
        Flag_100ms = 0;
    }
    if (Flag_500ms) {
        //Acciones para 500ms
        Flag_500ms = 0;
    }
    if (Flag_1000ms) {
        //Acciones para 1000ms
        if(Config_F_Init == 0) Config_T_Init++;
        Rele_Test_Tiempo++;
        Flag_1000ms = 0;
    }
}

void LED_Init(void) {
    TRISCbits.RC4 = 0;
    TRISEbits.TRISE0 = 0;
    TRISEbits.TRISE1 = 0;
    TRISEbits.TRISE2 = 0;
    //RB4 y RB5 son RELE2 y RELE1 (activos en 0): los configura Relay_Init()
    TRISBbits.TRISB6 = 0;
    TRISBbits.TRISB7 = 0;
    LED1 = 0;
    LED2 = 0;
    LED3 = 0;
    LED4 = 0;
    LED7 = 0;
    LED8 = 0;
}

/* =====================================================================
 *  MODO SETPOINT (State_Proceso = CONFIG)
 *
 *  SET (en RUN) -> LEDs SUM + RET, texto "SEtPOINt" desplazandose 2 s,
 *  luego muestra Reefer_Aux_Setpoint (copia de Reefer_Setpoint).
 *  UP / DOWN: +0.1 / -0.1 (mantenidos: repiten y aceleran).
 *  3 s sin UP/DOWN -> el valor parpadea.
 *  ENTER >= 3 s  -> guarda (RAM + EEPROM), muestra "GUArdAdO" y vuelve a RUN.
 *  ENTER <  2 s  -> sale sin guardar.
 *  15 s sin presionar ninguna tecla -> sale sin guardar.
 * ===================================================================== */
#define CFG_TEXTO     0           /* fase 1: texto "SEtPOINt"    */
#define CFG_EDICION   1           /* fase 2: edicion del valor   */
#define CFG_GUARDADO  2           /* fase 3: texto "GUArdAdO"    */

#define SP_MIN_DEC    (-300)      /* limites en decimas: -30.0 C */
#define SP_MAX_DEC    (300)       /*                     +30.0 C */
#define SP_MIN_DEC_F  (SP_MIN_DEC * 9 / 5 + 320)   /* -22.0 F */
#define SP_MAX_DEC_F  (SP_MAX_DEC * 9 / 5 + 320)   /* +86.0 F */

#define CFG_T_PASO    2           /* x100 ms: 200 ms por paso del texto */
#define CFG_PASOS     10          /* 10 pasos x 200 ms = 2 s            */
#define CFG_T_QUIETO  30          /* x100 ms: 3 s sin UP/DOWN -> parpadeo */
#define CFG_T_BLINK   5           /* x100 ms: 500 ms encendido / apagado  */
#define CFG_T_SALIDA  150         /* x100 ms: 15 s sin teclas -> salir    */

/* "   SEtPOINt " : 3 espacios para que entre por la derecha */
static const unsigned char D_SETPOINT[12] = {
    0b00000000, //
    0b00000000, //
    0b00000000, //
    0b01101101, //S
    0b01111001, //E
    0b01111000, //t
    0b01110011, //P
    0b00111111, //O
    0b00000110, //I
    0b00110111, //N
    0b01111000, //t
    0b00000000  //
};

/* "   GUArdAdO " */
static const unsigned char D_GUARDADO[12] = {
    0b00000000, //
    0b00000000, //
    0b00000000, //
    0b00111101, //G
    0b00111110, //U
    0b01110111, //A
    0b01010000, //r
    0b01011110, //d
    0b01110111, //A
    0b01011110, //d
    0b00111111, //O
    0b00000000  //
};

static unsigned char Cfg_Fase = CFG_TEXTO;
static unsigned char Cfg_Inactivo = 0;  /* x100 ms sin ninguna tecla */
static unsigned char Cfg_Paso = 0;      /* posicion del texto */
static unsigned char Cfg_T = 0;         /* x100 ms: pasos del texto / parpadeo */
static unsigned char Cfg_Quieto = 0;    /* x100 ms sin tocar UP/DOWN */
static unsigned char Cfg_Visible = 1;   /* parpadeo: 1 = numero visible */
static unsigned char Cfg_Redibujar = 0;
static int Cfg_Dec = 0;                 /* setpoint en edicion, en decimas de
                                           la unidad en pantalla (C o F)  */

/* float -> decimas con redondeo (evita que 0.1 + 0.1 + ... muestre x.9) */
static int A_Decimas(float v) {
    return (int)(v * 10.0f + (v >= 0 ? 0.5f : -0.5f));
}

/* Setpoint en decimas de la unidad en pantalla -> grados C */
static float Dec_A_Celsius(int d) {
    if (Reefer_Celcius) return (float)d / 10.0f;
    return ((float)d / 10.0f - 32.0f) * 5.0f / 9.0f;
}

/* Recalcula Cfg_Dec desde Reefer_Aux_Setpoint (C) en la unidad actual */
static void Cfg_Sincronizar(void) {
    if (Reefer_Celcius) Cfg_Dec = A_Decimas(Reefer_Aux_Setpoint);
    else Cfg_Dec = A_Decimas(Reefer_Aux_Setpoint * 9.0f / 5.0f + 32.0f);
}

void Config_Tick100ms(void) {
    Cfg_T++;
    if (Cfg_Quieto < 255) Cfg_Quieto++;
    if (Keypad_Activa()) Cfg_Inactivo = 0;          /* tecla presionada */
    else if (Cfg_Inactivo < 255) Cfg_Inactivo++;
}

/* Vuelve a RUN (sin guardar) */
static void Config_Salir(void) {
    State_Proceso = RUN;
    T_Run = 0;
    Old_State = 100;
}

/* Tecla SET: entra al modo setpoint (solo desde RUN) */
void Config_Tecla_Set(void) {
    if (State_Proceso == RUN) {
        State_Proceso = CONFIG;
        Cfg_Fase = CFG_TEXTO;
        Cfg_Paso = 0;
        Cfg_T = 0;
        Cfg_Inactivo = 0;
        Old_State = 100;                        /* fuerza redibujar */
        HC595_Leds(LED595_SUM | LED595_RET);    /* SUM y RET a la vez */
    }
}

/* ENTER corto (< 2 s): salir sin guardar */
void Config_Enter_Corto(void) {
    if (State_Proceso == CONFIG && Cfg_Fase != CFG_GUARDADO) {
        Config_Salir();
    }
}

/* ENTER largo (>= 3 s): aceptar, guardar y mostrar "GUArdAdO" */
void Config_Enter_Largo(void) {
    if (State_Proceso == CONFIG && Cfg_Fase == CFG_EDICION) {
        Reefer_Setpoint = Reefer_Aux_Setpoint;  /* aceptar */
        Set_SP(Reefer_Setpoint);                /* guardar en EEPROM */
        Cfg_Fase = CFG_GUARDADO;
        Cfg_Paso = 0;
        Cfg_T = 0;
        Old_State = 100;
    }
}

/* Teclas UP / DOWN: Paso = +1 o -1 decima de la unidad en pantalla
 * (0.1 C en Celsius, 0.1 F en Fahrenheit). Reefer_Aux_Setpoint queda en C. */
void Config_Cambiar(signed char Paso) {
    int d, Min, Max;
    if (State_Proceso != CONFIG || Cfg_Fase != CFG_EDICION) return;

    if (Reefer_Celcius) { Min = SP_MIN_DEC;   Max = SP_MAX_DEC;   }
    else                { Min = SP_MIN_DEC_F; Max = SP_MAX_DEC_F; }

    d = Cfg_Dec + Paso;
    if (d < Min) d = Min;
    if (d > Max) d = Max;
    Cfg_Dec = d;
    Reefer_Aux_Setpoint = Dec_A_Celsius(d);

    Cfg_Quieto = 0;         /* reinicia los 3 s */
    Cfg_Visible = 1;        /* deja de parpadear */
    Cfg_T = 0;
    Cfg_Redibujar = 1;
}

void Config_Tecla_Up(void)   { Config_Cambiar(+1); }
void Config_Tecla_Down(void) { Config_Cambiar(-1); }

/* =====================================================================
 *  POWER y C/F
 * ===================================================================== */

/* =====================================================================
 *  CONTROL DE REFRIGERACION
 *
 *  Secuencia de arranque: EVAP_HIGH -> 2 s -> CONDENSADOR -> 2 s -> COMPRESOR
 *  Frescos   (SP >= 0): apaga si Suministro <= SP-2.0, arranca si >= SP+1.0
 *  Congelado (SP <  0): apaga si Retorno    <= SP-1.0, arranca si >= SP+0.5
 *  Sensor en falla: frescos usa Retorno si falla Suministro; congelado usa
 *  Suministro si falla Retorno; si fallan los dos, el frio queda apagado.
 *  Compresor: minimo 2 min apagado antes de volver a encender.
 *  Defrost: todo apagado + DEFROST; termina con Evaporador >= 16.0 C o a
 *  los 30 min (si el sensor del evaporador falla, solo por tiempo).
 * ===================================================================== */
static void Mostrar_Texto(const unsigned char *Texto, unsigned char Paso);

#define CTRL_ARRANQUE   0       /* secuencia de encendido en curso */
#define CTRL_ENFRIANDO  1       /* EVAP_HIGH + CONDENSADOR + COMPRESOR on */
#define CTRL_PARADO     2       /* setpoint alcanzado: frio apagado */

static unsigned char Ctrl_Estado = CTRL_ARRANQUE;
static unsigned char Ctrl_Paso = 0;     /* paso de la secuencia de arranque */
static unsigned char Ctrl_T = 0;        /* x100 ms */
static unsigned char Ctrl_Sensores = 0; /* 1 = ya hubo una lectura de sensores */
static unsigned int  Comp_Off_T = COMP_T_DESCANSO; /* x100 ms que lleva apagado el
                                           compresor. Inicia "descansado": al energizar
                                           arranca sin esperar los 2 min */

void Control_Apagar_Todo(void) {
    COMPRESOR = RELAY_OFF;
    CONDENSADOR = RELAY_OFF;
    DEFROST = RELAY_OFF;
    ECONOMIZER = RELAY_OFF;
    BYPASS = RELAY_OFF;
    EVAP_LOW = RELAY_OFF;
    EVAP_HIGH = RELAY_OFF;
}

static void Control_Apagar_Frio(void) {
    COMPRESOR = RELAY_OFF;      /* primero el compresor */
    CONDENSADOR = RELAY_OFF;
    EVAP_HIGH = RELAY_OFF;
}

/* Prepara la secuencia de arranque (empieza en el siguiente tick) */
static void Control_Iniciar_Secuencia(void) {
    Ctrl_Estado = CTRL_ARRANQUE;
    Ctrl_Paso = 0;
    Ctrl_T = 0;
}

static void Control_Refrigeracion(void) {
    float Sp = Reefer_Setpoint;
    unsigned char Fresco = (Sp >= 0.0f);     /* SP >= 0: frescos, < 0: congelado */
    unsigned char Falla_Sum = NTC_FALLA(Reefer_Suministro);
    unsigned char Falla_Ret = NTC_FALLA(Reefer_Retorno);
    float Sensor, Dif_Off, Dif_On;

    DEFROST = RELAY_OFF;

    /* Los dos sensores en falla: frio apagado por seguridad */
    if (Falla_Sum && Falla_Ret) {
        Control_Apagar_Frio();
        Ctrl_Estado = CTRL_PARADO;
        return;
    }

    /* Sensor de control segun el modo, con respaldo si el principal falla */
    if (Fresco) {
        Sensor  = Falla_Sum ? Reefer_Retorno : Reefer_Suministro;
        Dif_Off = FRESCO_OFF_DIF;
        Dif_On  = FRESCO_ON_DIF;
    } else {
        Sensor  = Falla_Ret ? Reefer_Suministro : Reefer_Retorno;
        Dif_Off = CONGELADO_OFF_DIF;
        Dif_On  = CONGELADO_ON_DIF;
    }

    switch (Ctrl_Estado) {
        case CTRL_ARRANQUE:
            Ctrl_T++;
            if (Ctrl_Paso == 0) {
                EVAP_HIGH = RELAY_ON;
                Ctrl_Paso = 1;
                Ctrl_T = 0;
            } else if (Ctrl_Paso == 1 && Ctrl_T >= CTRL_T_PASO) {
                CONDENSADOR = RELAY_ON;
                Ctrl_Paso = 2;
                Ctrl_T = 0;
            } else if (Ctrl_Paso == 2 && Ctrl_T >= CTRL_T_PASO &&
                       Comp_Off_T >= COMP_T_DESCANSO) {
                /* 2 s despues del condensador Y al menos 2 min de descanso */
                COMPRESOR = RELAY_ON;
                Ctrl_Estado = CTRL_ENFRIANDO;
            }
            break;

        case CTRL_ENFRIANDO:
            if (Sensor <= Sp - Dif_Off) {
                Control_Apagar_Frio();
                Ctrl_Estado = CTRL_PARADO;
            }
            break;

        case CTRL_PARADO:
        default:
            if (Sensor >= Sp + Dif_On) Control_Iniciar_Secuencia();
            break;
    }
}

/* ---- Deshielo: textos y tiempos del display ---- */
#define DEF_TEXTO       0           /* "dEFrOSt" desplazandose (2 s) */
#define DEF_TEMP        1           /* temperatura del sensor (2 s)  */
#define DEF_T_TEMP      20          /* x100 ms: 2 s mostrando la temperatura */

/* "   dEFrOSt  " */
static const unsigned char D_DESHIELO[12] = {
    0b00000000, //
    0b00000000, //
    0b00000000, //
    0b01011110, //d
    0b01111001, //E
    0b01110001, //F
    0b01010000, //r
    0b00111111, //O
    0b01101101, //S
    0b01111000, //t
    0b00000000, //
    0b00000000  //
};

static unsigned char Def_Fase = DEF_TEXTO;
static unsigned char Def_Paso = 0;
static unsigned char Def_T = 0;         /* x100 ms (display) */
static unsigned int  Def_Tiempo = 0;    /* x100 ms de defrost (maximo 30 min) */

/* Tecla DEFROST: en RUN apaga todo al instante y enciende DEFROST */
void Config_Tecla_Defrost(void) {
    if (State_Proceso != RUN) return;
    Control_Apagar_Todo();
    DEFROST = RELAY_ON;
    State_Proceso = DESHIELO;
    Def_Fase = DEF_TEXTO;
    Def_Paso = 0;
    Def_T = 0;
    Def_Tiempo = 0;
    Old_State = 100;
}

/* Cada 100 ms (Clock_System): maneja los reles segun el estado */
void Control_Task(void) {
    if (ADC_Nuevo) Ctrl_Sensores = 1;

    /* Tiempo de descanso del compresor */
    if (COMPRESOR == RELAY_OFF) {
        if (Comp_Off_T < 65535u) Comp_Off_T++;
    } else {
        Comp_Off_T = 0;
    }

    /* Esperar a leer la EEPROM (setpoint, power) y la 1ra lectura de sensores */
    if (Config_F_Init == 0 || Ctrl_Sensores == 0) {
        Control_Apagar_Todo();
        Control_Iniciar_Secuencia();
        return;
    }

    switch (State_Proceso) {
        case RUN:
        case CONFIG:                    /* editando setpoint: el control sigue */
            Control_Refrigeracion();
            break;

        case DESHIELO:
            Def_T++;
            if (Def_Tiempo < 65535u) Def_Tiempo++;
            COMPRESOR = RELAY_OFF;
            CONDENSADOR = RELAY_OFF;
            EVAP_HIGH = RELAY_OFF;
            DEFROST = RELAY_ON;
            /* Fin: evaporador >= 16 C (si el sensor esta bien) o 30 min */
            if ((!NTC_FALLA(Reefer_Evaporador) && Reefer_Evaporador >= DEFROST_FIN) ||
                Def_Tiempo >= DEFROST_T_MAX) {
                /* fin del defrost: volver a RUN con la secuencia de arranque */
                DEFROST = RELAY_OFF;
                State_Proceso = RUN;
                V_Run = 0;
                T_Run = 0;
                Old_State = 100;
                Control_Iniciar_Secuencia();
            }
            break;

        default:                        /* INIT, APAGADO */
            Control_Apagar_Todo();
            Control_Iniciar_Secuencia(); /* al volver a RUN arranca la secuencia */
            break;
    }
}

static void Print_Deshielo(void) {
    if (Def_Fase == DEF_TEXTO) {
        if (Old_State != State_Proceso) {
            Mostrar_Texto(D_DESHIELO, Def_Paso);
            HC595_Leds(LED595_DEFR);
            Old_State = State_Proceso;
        }
        if (Def_T >= CFG_T_PASO) {              /* 200 ms por paso */
            Def_T = 0;
            Def_Paso++;
            Old_State = 100;
            if (Def_Paso >= CFG_PASOS) {        /* 10 pasos = 2 s */
                Def_Fase = DEF_TEMP;
            }
        }
    } else {
        if (Old_State != State_Proceso) {
            Display_Upload(Reefer_Evaporador);  /* sensor de defrost */
            HC595_Leds(LED595_DEFR);
            Old_State = State_Proceso;
        }
        if (Def_T >= DEF_T_TEMP) {              /* 2 s */
            Def_T = 0;
            Def_Paso = 0;
            Def_Fase = DEF_TEXTO;               /* repetir el mensaje */
            Old_State = 100;
        }
    }
}

/* " OFF" */
static const unsigned char D_APAGADO[4] = {
    0b00000000, //
    0b00111111, //O
    0b01110001, //F
    0b01110001  //F
};

/* Tecla POWER (mantenida 2 s): alterna encendido / apagado y lo guarda en EEPROM.
 * Por ahora solo cambia el display (los reles se manejaran despues). */
void Config_Tecla_Power(void) {
    if (Reefer_Power == 1) {
        Set_Power_Off();            /* Reefer_Power = 0 + EEPROM */
        Control_Apagar_Todo();      /* reles apagados al instante */
        State_Proceso = APAGADO;    /* (si estaba en setpoint, sale sin guardar) */
    } else {
        Set_Power_On();             /* Reefer_Power = 1 + EEPROM */
        State_Proceso = RUN;
        V_Run = 0;                  /* empieza mostrando suministro */
        T_Run = 0;
    }
    Old_State = 100;                /* redibujar ya */
}

/* Tecla VISTA: alterna C/F, lo guarda y redibuja el display al instante */
void Config_Tecla_Vista(void) {
    if (Reefer_Celcius == 0) Reefer_Celcius = 1;
    else Reefer_Celcius = 0;
    Set_Tipo(Reefer_Celcius);
    if (State_Proceso == CONFIG && Cfg_Fase == CFG_EDICION) {
        Cfg_Sincronizar();          /* seguir editando en la nueva unidad */
    }
    Old_State = 100;                /* RUN: redibuja la vista actual */
    Cfg_Redibujar = 1;              /* CONFIG: redibuja el setpoint  */
}

/* Muestra 4 caracteres de un texto de 12, a partir de la posicion Paso */
static void Mostrar_Texto(const unsigned char *Texto, unsigned char Paso) {
    for (unsigned char k = 0; k < 4; k++) {
        unsigned char p = Paso + k;
        if (p >= 12) p -= 12;
        Show_Display[k] = Texto[p];
    }
}

static void Print_Config(void) {
    /* Salida automatica: 15 s sin presionar ninguna tecla (sin guardar) */
    if (Cfg_Fase != CFG_GUARDADO && Cfg_Inactivo >= CFG_T_SALIDA) {
        Config_Salir();
        return;
    }

    if (Cfg_Fase == CFG_GUARDADO) {
        /* ---- "GUArdAdO" desplazandose (2 s) y regreso a RUN ---- */
        if (Old_State != State_Proceso) {
            Mostrar_Texto(D_GUARDADO, Cfg_Paso);
            HC595_Leds(LED595_SUM | LED595_RET);
            Old_State = State_Proceso;
        }
        if (Cfg_T >= CFG_T_PASO) {
            Cfg_T = 0;
            Cfg_Paso++;
            Old_State = 100;
            if (Cfg_Paso >= CFG_PASOS) {
                Config_Salir();
                V_Run = 4;          /* mostrar el setpoint recien guardado */
            }
        }
    } else if (Cfg_Fase == CFG_TEXTO) {
        /* ---- Fase 1: "SEtPOINt" desplazandose (2 s) ---- */
        if (Old_State != State_Proceso) {
            Mostrar_Texto(D_SETPOINT, Cfg_Paso);
            Old_State = State_Proceso;
        }
        if (Cfg_T >= CFG_T_PASO) {
            Cfg_T = 0;
            Cfg_Paso++;
            Old_State = 100;
            if (Cfg_Paso >= CFG_PASOS) {
                /* fin del texto: pasar a edicion */
                Cfg_Fase = CFG_EDICION;
                Reefer_Aux_Setpoint = Reefer_Setpoint;
                Cfg_Sincronizar();      /* C o F segun la pantalla */
                Cfg_Quieto = 0;
                Cfg_Visible = 1;
                Cfg_Redibujar = 1;
            }
        }
    } else {
        /* ---- Fase 2: edicion del valor ---- */
        if (Cfg_Quieto >= CFG_T_QUIETO) {
            /* 3 s sin UP/DOWN: parpadear */
            if (Cfg_T >= CFG_T_BLINK) {
                Cfg_T = 0;
                Cfg_Visible = !Cfg_Visible;
                Cfg_Redibujar = 1;
            }
        }
        if (Cfg_Redibujar || Old_State != State_Proceso) {
            if (Cfg_Visible) {
                Display_Upload(Reefer_Aux_Setpoint);
            } else {
                Show_Display[0] = D_Clear;
                Show_Display[1] = D_Clear;
                Show_Display[2] = D_Clear;
                Show_Display[3] = D_Clear;
            }
            HC595_Leds(LED595_SUM | LED595_RET);
            Cfg_Redibujar = 0;
            Old_State = State_Proceso;
        }
    }
}

void Print_State(void) {
    /* Al arrancar, Config_Init() lee Reefer_Power de la EEPROM:
     * si quedo apagado, pasar a APAGADO */
    if (State_Proceso == RUN && Reefer_Power == 0) {
        State_Proceso = APAGADO;
        Old_State = 100;
    }
    if (State_Proceso == APAGADO) {
        if (Old_State != State_Proceso) {
            Show_Display[0] = D_APAGADO[0];
            Show_Display[1] = D_APAGADO[1];
            Show_Display[2] = D_APAGADO[2];
            Show_Display[3] = D_APAGADO[3];
            HC595_Leds(LED595_CLEAR);
            Old_State = State_Proceso;
        }
        return;
    }
    if (State_Proceso == DESHIELO) {
        Print_Deshielo();
        return;
    }
    if (State_Proceso == CONFIG) {
        Print_Config();
        return;
    }
    if (State_Proceso == INIT) {
        if (Old_State != State_Proceso) {
            char pos1 = V_Inicio;
            char pos2 = V_Inicio + 1;
            char pos3 = V_Inicio + 2;
            char pos4 = V_Inicio + 3;
            if (pos2 > 7) pos2 -= 8;
            if (pos3 > 7) pos3 -= 8;
            if (pos4 > 7) pos4 -= 8;
            Show_Display[0] = D_INIT[pos1];
            Show_Display[1] = D_INIT[pos2];
            Show_Display[2] = D_INIT[pos3];
            Show_Display[3] = D_INIT[pos4];
            Old_State = State_Proceso;
        }
        if (T_Inicio > 2) {
            V_Inicio++;
            Old_State = 100;
            if (V_Inicio > 7) V_Inicio = 0;
            T_Inicio = 0;
        }
    }
    if (State_Proceso == RUN) {
        if (Old_State != State_Proceso) {
            //IMPRIME SUMINISTRO
            if (V_Run == 0) {
                Display_Upload(Reefer_Suministro);
                HC595_Leds(LED595_SUM);
            }
            //IMPRIME RETIRNO
            if (V_Run == 1) {
                Display_Upload(Reefer_Retorno);
                HC595_Leds(LED595_RET);
            }
            //IMPRIME EVAPORADOR
            if (V_Run == 2) {
                Display_Upload(Reefer_Evaporador);
                HC595_Leds(LED595_DEFR);
            }
            //INDICA EL SETPOINT
            if (V_Run == 3) {
                if(Reefer_Celcius == 0){
                    Show_Display[0] = 0b01110001;
                }else{
                    Show_Display[0] = 0b00111001;
                }
                Show_Display[1] = 0b01000000;;
                Show_Display[2] = D_SP[2];
                Show_Display[3] = D_SP[3];
                HC595_Leds(LED595_CLEAR);
                T_Run = 10;
            }
            //INDICA EL SETPOINT
            if (V_Run == 4) {
                Display_Upload(Reefer_Setpoint);
                HC595_Leds(LED595_CLEAR);
            }
            //INDICA RUN
            if (V_Run == 5) {
                Show_Display[0] = D_RUN[0];
                Show_Display[1] = D_RUN[1];
                Show_Display[2] = D_RUN[2];
                Show_Display[3] = D_RUN[3];
                HC595_Leds(LED595_CLEAR);
                T_Run = 10;
            }
            Old_State = State_Proceso;
        }
        if (T_Run >= 30) {//CAMBIA AQUI EL TIEMPO PARA
            V_Run++;
            if (V_Run > 5) V_Run = 0;
            Old_State = 100;
            T_Run = 0;
        }
    }
}

void Relay_Init(void) {
    Set_Port_Rele(0);   //PRIMERO el latch en OFF (activos en 0), luego salidas
    TRISBbits.TRISB5 = 0;
    TRISBbits.TRISB4 = 0;
    TRISBbits.TRISB3 = 0;
    TRISBbits.TRISB2 = 0;
    TRISBbits.TRISB1 = 0;
    TRISBbits.TRISB0 = 0;
    TRISDbits.TRISD6 = 0;
    TRISDbits.TRISD5 = 0;
    Set_Port_Rele(0);
}

void Set_Port_Rele(unsigned char Valor) {
    Valor = ~Valor;
    RELE1 = Valor & 0b1;
    RELE2 = (Valor >> 1) & 0b1;
    RELE3 = (Valor >> 2) & 0b1;
    RELE4 = (Valor >> 3) & 0b1;
    RELE5 = (Valor >> 4) & 0b1;
    RELE6 = (Valor >> 5) & 0b1;
    RELE7 = (Valor >> 6) & 0b1;
    RELE8 = (Valor >> 7) & 0b1;
}