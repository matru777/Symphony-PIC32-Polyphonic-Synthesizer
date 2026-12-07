#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdint.h>
#include <stdbool.h>
#include "firmware_config.h"
#include "synth.h"
#if SYMPHONY_STAGE >= 5 && (PBCLK_HZ/(2u*(SPI2_BRG_VALUE+1u)*32u) != SYNTH_FS)
#error Synth frequency must equal actual I2S LRCLK.
#endif
extern volatile uint32_t diag_devid, diag_osccon, diag_reset_reason, diag_fault;
extern volatile uint16_t diag_key_raw, diag_key_stable, diag_key_down, diag_key_up;
extern volatile uint32_t diag_key_events, diag_scans, diag_max_scan_ticks;
extern volatile uint16_t diag_adc_raw[2], diag_adc_filtered[2];
extern volatile uint32_t diag_adc_timeouts;
extern volatile uint32_t diag_audio_blocks, diag_audio_faults, diag_spi_underruns;
extern volatile uint32_t diag_dma_ptr, diag_dma_flags, diag_max_render_ticks, diag_max_copy_ticks;
extern volatile uint32_t diag_audio_recoveries, diag_spi_status, diag_pps;
extern volatile uint32_t diag_dma_boundaries, diag_dma_errors, diag_deadline_misses;
extern volatile uint32_t diag_max_active_voices;
uint32_t clock_now(void);
bool elapsed(uint32_t now, uint32_t previous, uint32_t interval);
void system_init(void);
void led_set(bool on);
void led_toggle(void);
void fatal(uint32_t code);
void rows_idle(void);
void row_select(uint8_t r);
uint8_t columns_read(void);
void keyboard_service(Synth *s, bool play, bool controls);
void adc_init(void);
void adc_service(Synth *s);
void i2s_configure(void);
void i2s_start(void);
void i2s_stop(void);
void i2s_poll_service(Synth *s);
void audio_dma_init(void);
void audio_dma_service(Synth *s);
int16_t audio_next_sample(Synth *s);
#endif
