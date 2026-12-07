#ifndef SYMPHONY_SYNTH_H
#define SYMPHONY_SYNTH_H
#include <stdint.h>
#include <stdbool.h>

/* 40 MHz PBCLK, SPI2BRG=19, 32 BCLK/stereo frame. */
#define SYNTH_FS 31250u
#define SYNTH_VOICES 4u
#define SYNTH_KEYS 12u
#define SYNTH_OCTAVES 4u /* C3...B6 */
#define ENV_MAX (1u << 24)
#define AUDIO_HALF 128u

typedef enum { WAVE_SINE, WAVE_TRIANGLE, WAVE_SQUARE, WAVE_SAW, WAVE_COUNT } Wave;
typedef enum { ENV_IDLE, ENV_ATTACK, ENV_SUSTAIN, ENV_RELEASE, ENV_STEAL } EnvStage;
typedef struct {
    uint32_t level, step, remainder, error, duration, left;
    EnvStage stage;
} Envelope;
typedef struct {
    Envelope env;
    uint32_t phase, increment, age;
    uint8_t key, note, wave;
    bool pending;
    uint8_t pending_key, pending_note, pending_wave;
    uint32_t pending_age, pending_attack;
} Voice;
typedef struct {
    Voice v[SYNTH_VOICES];
    uint16_t pressed;
    uint8_t octave, wave, limit;
    bool hold;
    uint32_t attack_frames, release_frames, age, steals, clip_count;
} Synth;

uint32_t synth_frames(uint32_t ms);
uint32_t note_increment(uint8_t midi);
int16_t oscillator_sample(uint32_t phase, uint8_t wave, uint8_t midi);
void envelope_start(Envelope *e, EnvStage stage, uint32_t duration);
void envelope_tick(Envelope *e);
void synth_init(Synth *s, uint8_t voice_limit);
void synth_set_times(Synth *s, uint16_t attack_ms, uint16_t release_ms);
void synth_set_pots(Synth *s, uint16_t attack, uint16_t release);
void synth_note_on(Synth *s, uint8_t key);
void synth_note_off(Synth *s, uint8_t key);
void synth_hold(Synth *s, bool on);
void synth_controls(Synth *s, uint16_t down, uint16_t up);
int16_t synth_sample(Synth *s);
uint8_t synth_active_count(const Synth *s);
#endif
