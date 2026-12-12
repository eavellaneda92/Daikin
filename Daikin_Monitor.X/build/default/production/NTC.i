# 1 "NTC.c"
# 1 "<built-in>" 1
# 1 "<built-in>" 3
# 285 "<built-in>" 3
# 1 "<command line>" 1
# 1 "<built-in>" 2
# 1 "C:/Program Files/Microchip/MPLABX/v6.15/packs/Microchip/PIC18Fxxxx_DFP/1.4.151/xc8\\pic\\include/language_support.h" 1 3
# 2 "<built-in>" 2
# 1 "NTC.c" 2
# 1 "./NTC.h" 1
# 30 "./NTC.h"
# 1 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/stdint.h" 1 3



# 1 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/musl_xc8.h" 1 3
# 5 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/stdint.h" 2 3
# 26 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/stdint.h" 3
# 1 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/bits/alltypes.h" 1 3
# 133 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/bits/alltypes.h" 3
typedef unsigned __int24 uintptr_t;
# 148 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/bits/alltypes.h" 3
typedef __int24 intptr_t;
# 164 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/bits/alltypes.h" 3
typedef signed char int8_t;




typedef short int16_t;




typedef __int24 int24_t;




typedef long int32_t;





typedef long long int64_t;
# 194 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/bits/alltypes.h" 3
typedef long long intmax_t;





typedef unsigned char uint8_t;




typedef unsigned short uint16_t;




typedef __uint24 uint24_t;




typedef unsigned long uint32_t;





typedef unsigned long long uint64_t;
# 235 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/bits/alltypes.h" 3
typedef unsigned long long uintmax_t;
# 27 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/stdint.h" 2 3

typedef int8_t int_fast8_t;

typedef int64_t int_fast64_t;


typedef int8_t int_least8_t;
typedef int16_t int_least16_t;

typedef int24_t int_least24_t;
typedef int24_t int_fast24_t;

typedef int32_t int_least32_t;

typedef int64_t int_least64_t;


typedef uint8_t uint_fast8_t;

typedef uint64_t uint_fast64_t;


typedef uint8_t uint_least8_t;
typedef uint16_t uint_least16_t;

typedef uint24_t uint_least24_t;
typedef uint24_t uint_fast24_t;

typedef uint32_t uint_least32_t;

typedef uint64_t uint_least64_t;
# 148 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/stdint.h" 3
# 1 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/bits/stdint.h" 1 3
typedef int16_t int_fast16_t;
typedef int32_t int_fast32_t;
typedef uint16_t uint_fast16_t;
typedef uint32_t uint_fast32_t;
# 149 "C:\\Program Files\\Microchip\\xc8\\v3.00\\pic\\include\\c99/stdint.h" 2 3
# 31 "./NTC.h" 2
# 44 "./NTC.h"
float NTC_Temperatura(uint16_t Adc);
# 2 "NTC.c" 2






static const uint16_t NTC_Tabla[91] = {
              52810, 49850, 47070, 44460, 42020, 39720, 37560, 35530, 33630, 31830,
              30150, 28560, 27060, 25660, 24330, 23080, 21910, 20800, 19750, 18760,
              17830, 16950, 16120, 15330, 14590, 13880, 13220, 12590, 11990, 11430,
              10890, 10390, 9909, 9454, 9023, 8614, 8226, 7857, 7508, 7176,
               6860, 6560, 6275, 6004, 5747, 5501, 5268, 5046, 4834, 4633,
               4441, 4258, 4083, 3917, 3758, 3607, 3463, 3325, 3193, 3068,
               2948, 2833, 2724, 2619, 2519, 2423, 2331, 2244, 2160, 2080,
               2003, 1929, 1859, 1791, 1727, 1665, 1605, 1548, 1493, 1441,
               1390, 1342, 1296, 1251, 1208, 1167, 1128, 1090, 1054, 1018,
                985
};
# 28 "NTC.c"
float NTC_Temperatura(uint16_t Adc) {
    uint32_t R;
    uint8_t Bajo, Alto, Medio;
    uint16_t R_alta, R_baja;

    if (Adc >= 1015) return 999.0f;
    if (Adc <= 50) return -999.0f;


    R = (2000UL * (uint32_t)Adc + (1024UL - Adc) / 2UL) / (1024UL - Adc);

    if (R >= NTC_Tabla[0]) return (float)(-40);
    if (R <= NTC_Tabla[91 - 1]) return (float)((-40) + 91 - 1);


    Bajo = 0;
    Alto = 91 - 1;
    while ((uint8_t)(Alto - Bajo) > 1) {
        Medio = (uint8_t)((Bajo + Alto) / 2);
        if (R <= NTC_Tabla[Medio]) Bajo = Medio;
        else Alto = Medio;
    }

    R_alta = NTC_Tabla[Bajo];
    R_baja = NTC_Tabla[Alto];

    return (float)((-40) + (int8_t)Bajo)
         + (float)(R_alta - (uint16_t)R) / (float)(R_alta - R_baja);
}
