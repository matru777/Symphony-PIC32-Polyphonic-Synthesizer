#include <xc.h>
#include <cp0defs.h>
#include "platform.h"
#include "board_pins.h"
volatile uint32_t diag_devid,diag_osccon,diag_reset_reason,diag_fault;

uint32_t clock_now(void) { return (uint32_t)_CP0_GET_COUNT(); }
bool elapsed(uint32_t now,uint32_t previous,uint32_t interval) {
    return (uint32_t)(now-previous)>=interval;
}
void system_init(void) {
    /* Cooperative foreground only; DMA still receives peripheral IRQ events.
     * Also avoids erratum about duplicated CPU peripheral writes at interrupt entry. */
    (void)__builtin_disable_interrupts();
    IEC0=0; IEC1=0;
    /* Runtime JTAGEN control as well as the configuration fuse; keep GPIO free. */
    CFGCON &= ~_CFGCON_JTAGEN_MASK;
    diag_devid=DEVID;
    diag_reset_reason=RCON;
    diag_osccon=OSCCON;
    /* PIC32MX1XX/2XX does not expose CHECON/PFMWS used by MX3XX/4XX.
     * Keep reset wait-state settings; no unrelated-device prefetch writes. */
    /* Stage 1/2 use only LED and oscillator; no other application
     * interfaces are initialized. Keep all other GPIO as reset inputs. */
#if SYMPHONY_STAGE <= 2
    ANSELBCLR=LED_B;
    LATBCLR=LED_B;
    ODCBCLR=LED_B;
    TRISBCLR=LED_B;
#else
#if SYMPHONY_STAGE==4 || SYMPHONY_STAGE>=9
    ANSELA=BIT(0)|BIT(1);
#else
    ANSELA=0;
#endif
    ANSELB=0;
    TRISASET=BIT(0)|BIT(1)|ROW1_A;
    TRISBSET=COL_MASK|ROWS_B|AUDIO_B|BIT(10)|BIT(11)|BIT(14);
    LATACLR=ROW1_A;
    LATBCLR=ROWS_B|LED_B|AUDIO_B;
    ODCACLR=ROW1_A;
    ODCBCLR=ROWS_B|LED_B|AUDIO_B;
    CNPUACLR=ROW1_A;
    CNPUBCLR=COL_MASK|ROWS_B;
    CNPDACLR=ROW1_A;
    CNPDBCLR=COL_MASK|ROWS_B;
    TRISBCLR=LED_B;
#endif
#if SYMPHONY_STAGE != 1
    /* COSC=011 primary+PLL; SLOCK=1; PB divisor field=00 (1:1). */
    uint32_t start=clock_now();
    while (!(OSCCON&_OSCCON_SLOCK_MASK) && !elapsed(clock_now(),start,MS(10))) {}
    diag_osccon=OSCCON;
    if (((OSCCON&_OSCCON_COSC_MASK)>>_OSCCON_COSC_POSITION)!=3u ||
        !(OSCCON&_OSCCON_SLOCK_MASK) || (OSCCON&_OSCCON_PBDIV_MASK))
        fatal(1u);
#endif
}
void led_set(bool on) {
    if (on) LATBSET=LED_B;
    else LATBCLR=LED_B;
}
void led_toggle(void) { LATBINV=LED_B; }
void rows_idle(void) {
    TRISASET=ROW1_A; TRISBSET=ROWS_B;
}
void row_select(uint8_t r) {
    rows_idle();
    switch (r) {
        case 0: TRISBCLR=ROW0_B; break;
        case 1: TRISACLR=ROW1_A; break;
        case 2: TRISBCLR=ROW2_B; break;
        case 3: TRISBCLR=ROW3_B; break;
        default: break;
    }
}
uint8_t columns_read(void) { return (uint8_t)((~PORTB)&COL_MASK); }
void fatal(uint32_t code) {
    diag_fault=code;
#if SYMPHONY_STAGE >= 3
    rows_idle();
#endif
#if SYMPHONY_STAGE >= 5
    /* Abort audio DMA. On repeat underruns after a confirmed DMA stop, keep
     * both I2S clocks running and let IGNTUR transmit zeros. For init/bus
     * faults stop both clocks together. Hard-wired SD is not a GPIO. */
    DCH0ECONCLR=_DCH0ECON_SIRQEN_MASK;
    DCH0ECONSET=_DCH0ECON_CABORT_MASK;
    DCH0CONCLR=_DCH0CON_CHEN_MASK;
    if (code!=4u || !(SPI2CON&_SPI2CON_ON_MASK) || !(SPI2CON2&_SPI2CON2_IGNTUR_MASK)) {
        SPI2CONCLR=_SPI2CON_ON_MASK;
        TRISBSET=AUDIO_B;
    }
#endif
    led_set(true);
    for (;;) { /* debugger can inspect diag_fault; SW17 or power cycle to recover */ }
}
