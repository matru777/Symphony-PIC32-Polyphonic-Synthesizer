#include "synth.h"
#include "wavetables.h"

uint32_t note_increment(uint8_t midi) {
    return midi >= 48 && midi <= 95 ? phase_table[midi - 48u] : 0;
}

int16_t oscillator_sample(uint32_t phase, uint8_t wave, uint8_t midi) {
    uint8_t octave = midi >= 48 && midi <= 95 ? (uint8_t)((midi - 48u)/12u) : 0;
    if (wave >= WAVE_COUNT) wave = WAVE_SINE;
    uint8_t i = (uint8_t)(phase >> 24);
    uint8_t frac = (uint8_t)(phase >> 16);
    const int16_t *table = wave_table[wave][octave];
    int32_t a = table[i], b = table[(uint8_t)(i+1u)];
    /* int32 intermediate <= 65520*255; division by constant optimized by compiler. */
    return (int16_t)(a + ((b-a)*(int32_t)frac)/256);
}
