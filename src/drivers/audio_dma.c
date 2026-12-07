#include <xc.h>
#include <stdint.h>
#include "platform.h"
#include "board_pins.h"
#include "audio_ring.h"
volatile uint32_t diag_audio_blocks,diag_audio_faults,diag_audio_recoveries;
volatile uint32_t diag_dma_ptr,diag_dma_flags,diag_max_render_ticks,diag_max_copy_ticks;
volatile uint32_t diag_dma_boundaries,diag_dma_errors,diag_deadline_misses;
#if SPI2_TX_IRQ != _SPI2_TX_IRQ
#error SPI2 TX interrupt request differs from exact device header
#endif
#if AUDIO_HALF <= 32
#error DMA half must be larger than its 32-frame ownership guard
#endif
/* PIC32MX has no data cache; static aligned buffers, explicit MIPS sync.
 * One DMA auto-repeating source, contiguous ping-pong halves. Each 32-bit
 * bus write fills the low 16-bit FIFO word (upper bits ignored by SPI).
 * Source/destination/cell sizes are bytes, not samples. */
static volatile uint32_t dma_ring[2][AUDIO_HALF] __attribute__((aligned(16)));
static uint32_t staging[AUDIO_HALF];
static RingState ring;
static uint16_t filled;
static uint32_t refill_start,start_ticks,last_boundary;
static uint8_t consecutive_faults;
static uint16_t healthy_blocks;
static uint32_t pa(uintptr_t p) { return (uint32_t)(p & 0x1fffffffu); }
static void barrier(void) { __asm__ volatile("sync" ::: "memory"); }
static uint8_t events(uint32_t f) {
    return (uint8_t)(((f&_DCH0INT_CHSHIF_MASK)?RING_EVENT_HALF:0u)|
                     ((f&_DCH0INT_CHBCIF_MASK)?RING_EVENT_FULL:0u));
}
static bool stop_dma(void) {
    DCH0ECONCLR=_DCH0ECON_SIRQEN_MASK;
    DCH0ECONSET=_DCH0ECON_CABORT_MASK;
    DCH0CONCLR=_DCH0CON_CHEN_MASK;
    uint32_t t=clock_now();
    while (DCH0CON&_DCH0CON_CHBUSY_MASK)
        if (elapsed(clock_now(),t,MS(1))) return false;
    return true;
}
static void start_dma(bool start_clocks) {
    for (uint16_t i=0;i<AUDIO_HALF;i++) { dma_ring[0][i]=0; dma_ring[1][i]=0; }
    barrier();
    ring_reset(&ring); filled=0;
    DCH0CON=0; DCH0ECON=0; DCH0INT=0;
    DMACONSET=_DMACON_ON_MASK;
    DCH0SSA=pa((uintptr_t)&dma_ring[0][0]);
    DCH0DSA=pa((uintptr_t)&SPI2BUF);
    DCH0SSIZ=sizeof dma_ring;
    DCH0DSIZ=4u;
    DCH0CSIZ=4u;
    /* No CPU DMA ISR; channel flags polled. Persistent TX request IRQ 52,
     * STXISEL=11 requests when >=1 FIFO location is empty. */
    DCH0ECON=(_SPI2_TX_IRQ<<_DCH0ECON_CHSIRQ_POSITION)|_DCH0ECON_SIRQEN_MASK;
    DCH0CON=_DCH0CON_CHAEN_MASK|3u;
    IFS1CLR=_IFS1_SPI2TXIF_MASK|_IFS1_DMA0IF_MASK;
    DCH0CONSET=_DCH0CON_CHEN_MASK;
    start_ticks=last_boundary=clock_now();
    if (start_clocks) i2s_start();
}
void audio_dma_init(void) {
    i2s_configure();
    if (!stop_dma()) fatal(3u);
    start_dma(true);
}
static void recover(void) {
    ++diag_audio_faults;
    healthy_blocks=0;
    /* No writes to ring until channel confirmed inactive. Keep both I2S
     * clocks running: IGNTUR produces zero when the TX FIFO drains. */
    if (!stop_dma()) fatal(3u);
    if (++consecutive_faults>=3u) fatal(4u);
    SPI2STATCLR=_SPI2STAT_SPITUR_MASK|_SPI2STAT_SPIROV_MASK;
    ++diag_audio_recoveries;
    start_dma(false);
}
void audio_dma_service(Synth *s) {
    uint32_t now=clock_now(),flags=DCH0INT;
    uint8_t ev=events(flags);
    diag_dma_ptr=DCH0SPTR; diag_dma_flags=flags; diag_spi_status=SPI2STAT;
    if (flags&(_DCH0INT_CHERIF_MASK|_DCH0INT_CHTAIF_MASK)) {
        ++diag_dma_errors; recover(); return;
    }
    if (SPI2STAT&_SPI2STAT_SPITUR_MASK) {
        SPI2STATCLR=_SPI2STAT_SPITUR_MASK;
        if (elapsed(now,start_ticks,MS(2))) {
            ++diag_spi_underruns;
            recover(); return;
        }
    }
    if (SPI2STAT&_SPI2STAT_SPIROV_MASK) SPI2STATCLR=_SPI2STAT_SPIROV_MASK;
    if (elapsed(now,last_boundary,MS(6))) { ++diag_deadline_misses; recover(); return; }
    if (ev) {
        if (!ring_begin(&ring,ev)) { ++diag_deadline_misses; recover(); return; }
        ++diag_dma_boundaries;
        DCH0INTCLR=(ev==RING_EVENT_HALF)?_DCH0INT_CHSHIF_MASK:_DCH0INT_CHBCIF_MASK;
        last_boundary=refill_start=now;
        filled=0;
    }
    if (ring.writing<0) return;
    /* Render in small slices so the keyboard and ADC can be serviced;
     * staging is CPU-owned even if DMA misses the deadline. */
    for (uint8_t i=0;i<4u && filled<AUDIO_HALF;i++,filled++)
        staging[filled]=(uint16_t)audio_next_sample(s);
    if (filled<AUDIO_HALF) return;
    uint32_t dt=clock_now()-refill_start;
    if (dt>diag_max_render_ticks) diag_max_render_ticks=dt;
    uint8_t next=events(DCH0INT);
    uint32_t ptr=DCH0SPTR;
    if (!ring_safe_to_copy(&ring,ptr,next)) { ++diag_deadline_misses; recover(); return; }
    /* 32-cell guard allows for an 8-entry 16-bit TX FIFO (FRM table 23-5)
     * and one shift-register word. Conservatively: (32-9)*32us=736us.
     * Require <500us copy and verify this on hardware. */
    uint8_t target=(uint8_t)ring.writing;
    uint32_t before=clock_now();
    for (uint16_t j=0;j<AUDIO_HALF;j++) dma_ring[target][j]=staging[j];
    barrier();
    uint32_t copy=clock_now()-before;
    if (copy>diag_max_copy_ticks) diag_max_copy_ticks=copy;
    if (copy>=US(500) || events(DCH0INT)) { ++diag_deadline_misses; recover(); return; }
    ring_finish(&ring);
    ++diag_audio_blocks;
    /* Clear transient fault streak only after a sustained period. */
    if (healthy_blocks<256u) ++healthy_blocks;
    if (healthy_blocks==256u) consecutive_faults=0;
}
