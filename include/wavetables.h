#ifndef WAVETABLES_H
#define WAVETABLES_H
#include "synth.h"
extern const int16_t wave_table[WAVE_COUNT][SYNTH_OCTAVES][256];
extern const uint32_t phase_table[48];
#endif
