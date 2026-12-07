#include <xc.h>
#include "platform.h"
#include "board_pins.h"
volatile uint32_t diag_spi_underruns,diag_spi_status,diag_pps;
static uint32_t start_ticks;
#if SYMPHONY_STAGE == 6
static uint32_t pattern_position;
#endif
#if SYMPHONY_STAGE == 7 || SYMPHONY_STAGE == 8
static uint32_t tone_phase;
#endif

void i2s_configure(void) {
    /* True audio mode, not ordinary SPI. DS60001168L registers 17-1/17-3.
     * 16-bit slots require MODE32:MODE16=00 when AUDEN=1!
     * Both channels get one FIFO sample via AUDMONO, no stereo packing guess. */
    SPI2CONCLR=_SPI2CON_ON_MASK;
    __asm__ volatile("nop");
    SPI2CON=0; SPI2CON2=0;
    SPI2STATCLR=_SPI2STAT_SPITUR_MASK|_SPI2STAT_SPIROV_MASK|_SPI2STAT_FRMERR_MASK;
    TRISBSET=AUDIO_B;
    SYSKEY=0;
    SYSKEY=0xaa996655u;
    SYSKEY=0x556699aau;
    CFGCON &= ~_CFGCON_IOLOCK_MASK; /* interrupts disabled */
    RPB5R=PPS_SDO2;
    RPB9R=PPS_SS2;
    CFGCON |= _CFGCON_IOLOCK_MASK;
    SYSKEY=0;
    diag_pps=(RPB5R&15u)|((RPB9R&15u)<<4);
    if (diag_pps!=0x44u) fatal(2u);
    LATBCLR=AUDIO_B;
    TRISBCLR=AUDIO_B;
    SPI2BRG=SPI2_BRG_VALUE;
    /* DS61106G I2S master setup: CKP=1 (data transitions on falling
     * edges; receiver samples rising), FRMPOL=0, MODE32:MODE16=00.
     * PBCLK, SPIFE=0, enhanced FIFO, TX request whenever not full. */
    SPI2CON=_SPI2CON_ENHBUF_MASK|_SPI2CON_MSTEN_MASK|_SPI2CON_DISSDI_MASK|
            _SPI2CON_CKP_MASK|(3u<<_SPI2CON_STXISEL_POSITION);
    /* IGNROV (RX not wired), IGNTUR (zeros on underrun), AUDEN, AUDMONO,
     * AUDMOD=00 standard Philips I2S. */
    /* SPITUREN is essential for reliable SPITUR reporting in audio mode
     * per DS61106G §23.4.8. CPU interrupt enables remain clear. */
    SPI2CON2=_SPI2CON2_IGNROV_MASK|_SPI2CON2_IGNTUR_MASK|_SPI2CON2_AUDEN_MASK|
             _SPI2CON2_AUDMONO_MASK|_SPI2CON2_SPITUREN_MASK;
    IFS1CLR=_IFS1_SPI2EIF_MASK|_IFS1_SPI2RXIF_MASK|_IFS1_SPI2TXIF_MASK;
}
void i2s_start(void) {
    start_ticks=clock_now();
    SPI2CONSET=_SPI2CON_ON_MASK;
}
void i2s_stop(void) {
    SPI2CONCLR=_SPI2CON_ON_MASK;
    __asm__ volatile("nop");
}
int16_t audio_next_sample(Synth *s) {
#if SYMPHONY_STAGE == 5
    (void)s; return 0;
#elif SYMPHONY_STAGE == 6
    (void)s;
    /* Digital test only, speaker disconnected. Same word on both slots.
     * Alternating 0x1234 / 0xECA8, one per complete stereo frame. */
    return (++pattern_position&1u) ? 4660 : -4952;
#elif SYMPHONY_STAGE == 7 || SYMPHONY_STAGE == 8
    (void)s;
    int16_t v=(int16_t)(oscillator_sample(tone_phase,WAVE_SINE,69)/8);
    tone_phase+=note_increment(69);
    return v;
#else
    return synth_sample(s);
#endif
}
void i2s_poll_service(Synth *s) {
    /* Max 4 samples per service call, interrupts globally disabled.
     * Hardware duplicates one 16-bit word into two channels. */
    for (uint8_t i=0;i<4u && !(SPI2STAT&_SPI2STAT_SPITBF_MASK);i++)
        SPI2BUF=(uint16_t)audio_next_sample(s);
    diag_spi_status=SPI2STAT;
    if (SPI2STAT&_SPI2STAT_SPITUR_MASK) {
        if (elapsed(clock_now(),start_ticks,MS(2))) ++diag_spi_underruns;
        SPI2STATCLR=_SPI2STAT_SPITUR_MASK;
    }
    if (SPI2STAT&_SPI2STAT_SPIROV_MASK) SPI2STATCLR=_SPI2STAT_SPIROV_MASK;
}
