/* 
 * File:   Keypad.h
 * Author: LENOVO
 *
 * Created on 1 de diciembre de 2026, 11:36 AM
 */

#ifndef KEYPAD_H
#define	KEYPAD_H

#ifdef	__cplusplus
extern "C" {
#endif
#include "Config.h"
    
    
#define K_Enter PORTCbits.RC2
#define K_Down PORTDbits.RD0
#define K_Up PORTDbits.RD1
#define K_Select PORTDbits.RD3
#define K_Set PORTDbits.RD2
#define K_Vista PORTCbits.RC1
#define K_Select2 PORTCbits.RC0
#define K_Mode PORTDbits.RD4
#define K_Defrost PORTAbits.RA4
#define K_Power PORTAbits.RA5
    
#define P_Enter 0
#define P_Down 1
#define P_Up 2
#define P_Select 3
#define P_Set 4
#define P_Vista 5
#define P_Select2 6
#define P_Mode 7
#define P_Defrost 8
#define P_Power 9
     
#define M_Principal 0 //Pantalla de inicio
#define M_SP_Temp 1 //Entra a configurar la temperatura
#define M_Defrost 2 //Consulta si defrost o no
    
    char Menu_Estado = 0;
    
#define K_TECLAS      10    /* cantidad de teclas */
#define K_PRESIONADO  0     /* nivel del pin con la tecla presionada (pull-up) */
#define K_T_REBOTE    3     /* x 10 ms = 30 ms de antirrebote */

/* Auto-repeticion de UP / DOWN mantenidos (x 10 ms) */
#define K_T_REP_1     50    /* 500 ms hasta la primera repeticion        */
#define K_T_REP_LENTO 20    /* luego cada 200 ms (5 por segundo)         */
#define K_T_REP_RAPIDO 5    /* tras K_REP_ACELERA repeticiones: cada 50 ms */
#define K_REP_ACELERA 10    /* (20 por segundo = 2.0 C/s)                */

/* Pulsacion larga de ENTER (x 10 ms) */
#define K_T_LARGO     300   /* >= 3 s mantenido: aceptar y guardar      */
#define K_T_CORTO     200   /* <  2 s al soltar: salir sin guardar      */
#define K_T_POWER     200   /* POWER mantenido 2 s: encender / apagar   */

/* Funciones del modo setpoint (implementadas en Control.c) */
    void Config_Tecla_Set(void);
    void Config_Tecla_Up(void);
    void Config_Tecla_Down(void);
    void Config_Enter_Corto(void);
    void Config_Enter_Largo(void);
    void Config_Tecla_Power(void);
    void Config_Tecla_Vista(void);

    /*FUNCIONES*/
    void Keypad_Init(void);
    void Keypad_Tick10ms(void);  /* en Clock_System, bloque de 10 ms */
    void Keypad_Get(void);       /* en el while(1): detecta flanco de presion */
    void Keypad_Push(void);      /* en el while(1): valida y ejecuta la accion */
    unsigned char Keypad_Activa(void); /* 1 = hay alguna tecla presionada */
    
#ifdef	__cplusplus
}
#endif

#endif	/* KEYPAD_H */