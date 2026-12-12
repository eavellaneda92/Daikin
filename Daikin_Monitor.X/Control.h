/* 
 * File:   Control.h
 * Author: LENOVO
 *
 * Created on 10 de noviembre de 2026, 01:30 PM
 */

#ifndef CONTROL_H
#define	CONTROL_H

#ifdef	__cplusplus
extern "C" {
#endif

#include "Config.h"

#define LED1 LATCbits.LATC4
#define LED2 LATEbits.LATE0
#define LED3 LATEbits.LATE1
#define LED4 LATEbits.LATE2
#define LED5 LATBbits.LATB4
#define LED6 LATBbits.LATB5
#define LED7 LATBbits.LATB6
#define LED8 LATBbits.LATB7

#define L_SUMINISTRO LED2
#define L_RETORNO LED3
#define L_DEFROST LED4

    char cnt_100ms = 0;
    char cnt_500ms = 0;
    char cnt_1000ms = 0;
    char Flag_10ms = 0;
    char Flag_100ms = 0;
    char Flag_500ms = 0;
    char Flag_1000ms = 0;

    void Clock_Init(void);
    void Clock_Interruptor(void);
    void Clock_System(void);

    void LED_Init(void);

    /*PROCESO*/
#define INIT 1
#define RUN 2
#define CONFIG 3
#define APAGADO 6   /* Reefer_Power = 0: display "OFF" (no repetir otro estado) */
#define DESHIELO 4  /* proceso de defrost (antes "DEFROST": ese nombre ahora es el rele) */
#define POWER_OFF 5

    /* Modo setpoint (Control.c) */
    void Config_Tick100ms(void);
    void Config_Tecla_Set(void);
    void Config_Tecla_Up(void);
    void Config_Tecla_Down(void);
    void Config_Cambiar(signed char Paso);
    void Config_Enter_Corto(void);
    void Config_Enter_Largo(void);
    void Config_Tecla_Power(void);
    void Config_Tecla_Vista(void);
    void Config_Tecla_Defrost(void);

    /* Control de refrigeracion / defrost (cada 100 ms desde Clock_System) */
    void Control_Task(void);
    void Control_Apagar_Todo(void);

    char Old_State = 100;
    char State_Proceso = 0;
    void Print_State(void);

    /*VARIABLES PARA INICIO*/
    char V_Inicio = 0;
    char T_Inicio = 0;

    /*VARIABLES PARA RUN*/
    char V_Run = 0;
    char T_Run = 0;

#define RELE1 LATBbits.LATB5
#define RELE2 LATBbits.LATB4
#define RELE3 LATBbits.LATB3
#define RELE4 LATBbits.LATB2
#define RELE5 LATBbits.LATB1
#define RELE6 LATBbits.LATB0
#define RELE7 LATDbits.LATD6
#define RELE8 LATDbits.LATD5
#define RELAY_OFF 1
#define RELAY_ON 0

/* Funcion de cada rele */
#define COMPRESOR   RELE8
#define CONDENSADOR RELE7
#define DEFROST     RELE6
#define ECONOMIZER  RELE5
#define BYPASS      RELE4
#define EVAP_LOW    RELE3
#define EVAP_HIGH   RELE2

/* Control de temperatura (grados C) */
#define CTRL_T_PASO        20      /* x100 ms: 2 s entre pasos del arranque     */
#define FRESCO_OFF_DIF     2.0f    /* frescos: apaga si Suministro <= SP - 2.0  */
#define FRESCO_ON_DIF      1.0f    /* frescos: arranca si Suministro >= SP + 1.0*/
#define CONGELADO_OFF_DIF  1.0f    /* congelado: apaga si Retorno <= SP - 1.0   */
#define CONGELADO_ON_DIF   0.5f    /* congelado: arranca si Retorno >= SP + 0.5 */
#define DEFROST_FIN        16.0f   /* termina el defrost: sensor >= 16.0 C      */
#define DEFROST_T_MAX      18000u  /* x100 ms: 30 min maximo de defrost         */
#define COMP_T_DESCANSO    1200u   /* x100 ms: 2 min minimo apagado el compresor*/
    
    void Relay_Init(void);
    void Set_Port_Rele(unsigned char Valor);
    
    unsigned char Rele_Test_Tiempo = 0;
    unsigned char Rele_paso = 0;
    
    

#ifdef	__cplusplus
}
#endif

#endif	/* CONTROL_H */