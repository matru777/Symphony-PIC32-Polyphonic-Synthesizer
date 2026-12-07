#include "platform.h"
/* Global for MPLAB Watches. Observe only with audio disconnected or
 * nonintrusively; breakpoints interrupt real-time operation. */
Synth synth;
volatile uint32_t diag_stage=SYMPHONY_STAGE;
volatile uint32_t diag_active_voices;
volatile uint32_t diag_heartbeat;

int main(void) {
    system_init();
#if SYMPHONY_STAGE >= 3
    synth_init(&synth,SYMPHONY_STAGE==9?1:4);
#endif
#if SYMPHONY_STAGE==4 || SYMPHONY_STAGE>=9
    adc_init();
#endif
#if SYMPHONY_STAGE>=5 && (SYMPHONY_STAGE<=7 || SYMPHONY_POLL_AUDIO)
    i2s_configure(); i2s_start();
#elif SYMPHONY_STAGE>=8
    audio_dma_init();
#endif
    uint32_t last=clock_now();
    for (;;) {
#if SYMPHONY_STAGE==3
        keyboard_service(&synth,false,false);
        led_set(diag_key_stable!=0u);
#elif SYMPHONY_STAGE==4
        adc_service(&synth);
#elif SYMPHONY_STAGE>=5 && SYMPHONY_STAGE<=7
        i2s_poll_service(&synth);
#elif SYMPHONY_STAGE>=8
#if SYMPHONY_POLL_AUDIO
        i2s_poll_service(&synth);
#else
        audio_dma_service(&synth);
#endif
#if SYMPHONY_STAGE>=9
        /* Stage 9/10: test basic notes before introducing controls. */
        keyboard_service(&synth,true,SYMPHONY_STAGE==11);
        adc_service(&synth);
#endif
#endif
        uint32_t now=clock_now();
        if (elapsed(now,last,MS(SYMPHONY_STAGE==2?250:500))) {
            ++diag_heartbeat;
            last=now;
#if SYMPHONY_STAGE >= 3
            diag_active_voices=synth_active_count(&synth);
#endif
#if SYMPHONY_STAGE!=3
            led_toggle();
#endif
        }
    }
}
