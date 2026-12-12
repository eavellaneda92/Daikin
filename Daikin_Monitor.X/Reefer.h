/* 
 * File:   Reefer.h
 * Author: LENOVO
 *
 * Created on 9 de noviembre de 2026, 05:53 PM
 */

#ifndef REEFER_H
#define	REEFER_H

#ifdef	__cplusplus
extern "C" {
#endif

#include "Config.h"
    
#define DIR_SP 10
#define DIR_POWER 12
#define DIR_CELC 13
#define DIR_IMEI 14
    
    
    unsigned char IMEI[20];
    
    unsigned char Reefer_Power = 1;
    unsigned char Reefer_Celcius = 1;
    float Reefer_Setpoint = 0;
    float Reefer_Suministro = 0;
    float Reefer_Retorno = 0;
    float Reefer_Evaporador = 0;
    float Reefer_Aux_Setpoint = 0;

    unsigned char Config_T_Init = 0;
    unsigned char Config_F_Init = 0;
    
    void Config_Init(void);
    void Set_SP(float Valor);
    float Get_SP(void);
    void Set_Power_On(void);
    void Set_Power_Off(void);
    unsigned char Get_Power(void);
    void Set_Tipo(unsigned char Tipo);
    unsigned char Get_Tipo(void);
    void Set_IMEI(unsigned char *Data);
    void Get_IMEI(void);
    
    unsigned char EEPROM_Read(unsigned char Dir);
    void EEPROM_Write(unsigned char Dir, unsigned char Dato);


#ifdef	__cplusplus
}
#endif

#endif	/* REEFER_H */

