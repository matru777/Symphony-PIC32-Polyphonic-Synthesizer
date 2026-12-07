#include <xc.h>
#include "firmware_config.h"
/* PIC32MX250F128B only. Validate the pragma spellings in installed
 * XC32 4.45 / selected PIC32MX DFP before production build. */
#pragma config FPLLIDIV = DIV_2
#pragma config FPLLMUL = MUL_20
#pragma config FPLLODIV = DIV_2
#pragma config UPLLIDIV = DIV_2
#pragma config UPLLEN = OFF
#if SYMPHONY_STAGE == 1
#pragma config FNOSC = FRC
#pragma config POSCMOD = OFF
#else
#pragma config FNOSC = PRIPLL
#pragma config POSCMOD = XT /* 8MHz crystal: XTPLL 4–10MHz, HSPLL 10–25MHz (Table 30-17) */
#endif
#pragma config FSOSCEN = OFF
#pragma config IESO = OFF
#pragma config OSCIOFNC = OFF
#pragma config FPBDIV = DIV_1
#pragma config FCKSM = CSDCMD
#pragma config FWDTEN = OFF
#pragma config JTAGEN = OFF
#pragma config ICESEL = ICS_PGx2
#pragma config IOL1WAY = OFF
#pragma config FUSBIDIO = OFF
#pragma config FVBUSONIO = OFF
#pragma config CP = OFF
#pragma config BWP = OFF
#pragma config PWP = OFF
