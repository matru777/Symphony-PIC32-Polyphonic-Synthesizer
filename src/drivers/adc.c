#include <xc.h>
#include "board_pins.h"
#include "platform.h"
#include "input.h"
volatile uint16_t diag_adc_raw[2],diag_adc_filtered[2];
volatile uint32_t diag_adc_timeouts;
static PotFilter filters[2];
static uint8_t channel;
static bool active;
static uint32_t started,last;

void adc_init(void) {
    AD1CON1=0;
    __asm__ volatile("nop");
    AD1CON2=0; /* AVDD/AVSS refs, single sample, MUX A, no scan */
    /* PBCLK acquisition/conversion, ADCS=15, SAMC=24 TAD. This deliberately
     * uses a conservative conversion clock and long acquisition time. */
    AD1CON3=(24u<<_AD1CON3_SAMC_POSITION)|(15u<<_AD1CON3_ADCS_POSITION);
    AD1CHS=0;
    AD1CSSL=0;
    AD1CON1=(7u<<_AD1CON1_SSRC_POSITION)|_AD1CON1_ON_MASK;
    active=false; channel=0; last=clock_now()-MS(5);
}
void adc_service(Synth *s) {
    uint32_t now=clock_now();
    if (!active) {
        if (!elapsed(now,last,MS(5))) return; /* 100Hz per pot */
        uint32_t mux=channel?ADC_RELEASE_CHANNEL:ADC_ATTACK_CHANNEL;
        AD1CHS=mux<<_AD1CHS_CH0SA_POSITION;
        AD1CON1CLR=_AD1CON1_DONE_MASK;
        AD1CON1SET=_AD1CON1_SAMP_MASK;
        started=now; active=true; return;
    }
    if (!(AD1CON1&_AD1CON1_DONE_MASK)) {
        if (elapsed(now,started,MS(2))) { ++diag_adc_timeouts; adc_init(); }
        return;
    }
    uint16_t raw=(uint16_t)(ADC1BUF0&0x3ffu);
    diag_adc_raw[channel]=raw;
    diag_adc_filtered[channel]=pot_filter(&filters[channel],raw);
    channel^=1u; active=false; last=now;
    if (filters[0].valid && filters[1].valid) {
        uint16_t a=diag_adc_filtered[0],r=diag_adc_filtered[1];
#if POT_REVERSE
        a=1023u-a; r=1023u-r;
#endif
        synth_set_pots(s,a,r);
    }
}
