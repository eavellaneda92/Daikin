#include "Reefer.h"
#include "Uart.h"

unsigned char EEPROM_Read(unsigned char Dir) {
    while (EECON1bits.WR); //esperar si hay una escritura en curso
    EEADR = Dir;
    EECON1bits.EEPGD = 0; //memoria EEPROM (no FLASH)
    EECON1bits.CFGS = 0;
    EECON1bits.RD = 1; //leer
    return EEDATA;
}

void EEPROM_Write(unsigned char Dir, unsigned char Dato) {
    unsigned char Gie;

    while (EECON1bits.WR); //esperar si hay una escritura en curso
    EEADR = Dir;
    EEDATA = Dato;
    EECON1bits.EEPGD = 0;
    EECON1bits.CFGS = 0;
    EECON1bits.WREN = 1; //habilitar escritura

    Gie = INTCONbits.GIE; //secuencia obligatoria sin interrupciones
    INTCONbits.GIE = 0;
    EECON2 = 0x55;
    EECON2 = 0xAA;
    EECON1bits.WR = 1; //iniciar escritura
    INTCONbits.GIE = Gie;

    while (EECON1bits.WR); //esperar fin (~4 ms)
    EECON1bits.WREN = 0; //deshabilitar escritura
}

void Config_Init(void) {
    if (Config_F_Init == 0) {
        if (Config_T_Init >= 2) {
            if (EEPROM_Read(1) != 0x23) {
                Set_SP(Reefer_Setpoint);
                Set_Power_On();
                Set_Tipo(Reefer_Celcius);
                EEPROM_Write(1, 0x23);
            } else {
                Reefer_Setpoint = Get_SP();
                Reefer_Celcius = Get_Tipo();
                Reefer_Power = Get_Power();
            }
            Config_T_Init = 0;
            Config_F_Init = 1;
            
            Uart_WriteLine("Daikin Monitor listo");
            Uart_WriteString("Baud real: ");
            Uart_WriteULong(Uart_GetBaudReal());
            Uart_WriteString("  error: ");
            Uart_WriteInt(Uart_GetBaudError());
            Uart_WriteLine(" /1000");
        }
    }
}

void Set_SP(float Valor) {
    Valor = Valor * 10;
    int V = (int) Valor;
    EEPROM_Write(DIR_SP, (unsigned char) (V >> 8));
    EEPROM_Write(DIR_SP + 1, (unsigned char) (V & 0xFF));
}

float Get_SP(void) {
    int V = EEPROM_Read(DIR_SP);
    V = V << 8;
    V = V | EEPROM_Read(DIR_SP + 1);
    float G = V;
    G = G / 10;
    return G;
}

/* ---------------- POWER (DIR_POWER) ---------------- */
void Set_Power_On(void) {
    Reefer_Power = 1;
    if (EEPROM_Read(DIR_POWER) != 1) EEPROM_Write(DIR_POWER, 1);
}

void Set_Power_Off(void) {
    Reefer_Power = 0;
    if (EEPROM_Read(DIR_POWER) != 0) EEPROM_Write(DIR_POWER, 0);
}

unsigned char Get_Power(void) {
    unsigned char v = EEPROM_Read(DIR_POWER);
    if (v > 1) v = 1;              //EEPROM virgen (0xFF) -> encendido
    return v;
}

/* ---------------- TIPO C/F (DIR_CELC) ---------------- */
void Set_Tipo(unsigned char Tipo) {
    if (Tipo > 1) Tipo = 1;
    if (EEPROM_Read(DIR_CELC) != Tipo) EEPROM_Write(DIR_CELC, Tipo);
}

unsigned char Get_Tipo(void) {
    unsigned char v = EEPROM_Read(DIR_CELC);
    if (v > 1) v = 1;              //EEPROM virgen (0xFF) -> Celsius
    return v;
}

/* ---------------- IMEI (DIR_IMEI .. DIR_IMEI+19) ---------------- */
void Set_IMEI(unsigned char *Data) {
    for (unsigned char i = 0; i < sizeof(IMEI); i++) {
        unsigned char c = Data[i];
        if (EEPROM_Read(DIR_IMEI + i) != c) EEPROM_Write(DIR_IMEI + i, c);
        if (c == 0) break;         //fin de cadena
    }
}

void Get_IMEI(void) {
    for (unsigned char i = 0; i < sizeof(IMEI); i++) {
        IMEI[i] = EEPROM_Read(DIR_IMEI + i);
        if (IMEI[i] == 0 || IMEI[i] == 0xFF) { IMEI[i] = 0; break; }
    }
    IMEI[sizeof(IMEI) - 1] = 0;    //siempre terminada en '\0'
}