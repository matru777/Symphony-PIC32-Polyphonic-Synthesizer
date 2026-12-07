#include "synth.h"
#include <string.h>

static uint16_t keybit(uint8_t key) { return (uint16_t)(1u << key); }
static bool is_down(const Synth *s, uint8_t key) {
    return key < SYNTH_KEYS && (s->pressed & keybit(key)) != 0;
}
static uint32_t new_age(Synth *s) { return ++s->age; }
static bool older(uint32_t now, uint32_t a, uint32_t b) {
    /* Modular age works across wrap for bounded lifetimes. */
    return (uint32_t)(now-a) > (uint32_t)(now-b);
}
static void begin_voice(Voice *v, uint8_t key, uint8_t note, uint8_t wave,
                        uint32_t attack, uint32_t age) {
    memset(v, 0, sizeof(*v));
    v->key = key; v->note = note; v->wave = wave; v->age = age;
    v->increment = note_increment(note);
    envelope_start(&v->env, ENV_ATTACK, attack);
}
static void release_voice(Voice *v, uint32_t frames) {
    if (v->env.stage == ENV_ATTACK || v->env.stage == ENV_SUSTAIN) {
        if (!v->env.level) v->env.stage = ENV_IDLE;
        else envelope_start(&v->env, ENV_RELEASE, frames);
    }
}
void synth_init(Synth *s, uint8_t limit) {
    memset(s, 0, sizeof(*s));
    s->limit = (limit >= 1 && limit <= SYNTH_VOICES) ? limit : SYNTH_VOICES;
    s->octave = 1; /* C4...B4 */
    s->wave = WAVE_SINE;
    synth_set_times(s, 15, 180);
}
void synth_set_times(Synth *s, uint16_t attack_ms, uint16_t release_ms) {
    if (attack_ms < 5) attack_ms=5;
    if (attack_ms > 1000) attack_ms=1000;
    if (release_ms < 10) release_ms=10;
    if (release_ms > 2000) release_ms=2000;
    s->attack_frames = synth_frames(attack_ms);
    s->release_frames = synth_frames(release_ms);
}
void synth_set_pots(Synth *s, uint16_t attack, uint16_t release) {
    if (attack > 1023) attack = 1023;
    if (release > 1023) release = 1023;
    synth_set_times(s, (uint16_t)(5u + (995u*attack+511u)/1023u),
                    (uint16_t)(10u + (1990u*release+511u)/1023u));
}

static Voice *choose_voice(Synth *s, uint8_t key) {
    Voice *free_voice = 0, *quiet = 0, *old = 0;
    for (uint8_t i=0;i<s->limit;i++) {
        Voice *v=&s->v[i];
        /* Retrigger the same physical key, even if held or releasing. */
        if (v->pending && v->pending_key == key) return v;
        if (v->env.stage != ENV_IDLE && !v->pending && v->key == key) return v;
        if (v->env.stage==ENV_IDLE && !v->pending && !free_voice) free_voice=v;
        if (!v->pending && v->env.stage==ENV_RELEASE &&
            (!quiet || v->env.level < quiet->env.level)) quiet=v;
        uint32_t age=v->pending ? v->pending_age : v->age;
        if (!old || older(s->age,age,old->pending?old->pending_age:old->age)) old=v;
    }
    return free_voice ? free_voice : quiet ? quiet : old;
}
void synth_note_on(Synth *s, uint8_t key) {
    if (key >= SYNTH_KEYS || is_down(s,key)) return;
    s->pressed |= keybit(key);
    Voice *v=choose_voice(s,key);
    uint8_t note=(uint8_t)(48u+12u*s->octave+key);
    uint32_t age=new_age(s);
    if (v->env.stage==ENV_IDLE || !v->env.level) {
        begin_voice(v,key,note,s->wave,s->attack_frames,age);
        return;
    }
    /* Fade the old voice to zero before replacing. Four audible oscillators max. */
    ++s->steals;
    v->pending=true;
    v->pending_key=key; v->pending_note=note; v->pending_wave=s->wave;
    v->pending_age=age; v->pending_attack=s->attack_frames;
    if (v->env.stage!=ENV_STEAL) envelope_start(&v->env,ENV_STEAL,synth_frames(2));
}
void synth_note_off(Synth *s, uint8_t key) {
    if (key >= SYNTH_KEYS || !is_down(s,key)) return;
    s->pressed &= (uint16_t)~keybit(key);
    if (s->hold) return;
    for (uint8_t i=0;i<s->limit;i++) {
        Voice *v=&s->v[i];
        if (v->pending && v->pending_key==key) v->pending=false;
        if (v->key==key && !v->pending) release_voice(v,s->release_frames);
    }
}
void synth_hold(Synth *s, bool on) {
    if (s->hold == on) return;
    s->hold=on;
    if (!on) for (uint8_t i=0;i<s->limit;i++) {
        Voice *v=&s->v[i];
        if (v->pending && !is_down(s,v->pending_key)) v->pending=false;
        if (!v->pending && !is_down(s,v->key)) release_voice(v,s->release_frames);
    }
}
uint8_t synth_active_count(const Synth *s) {
    uint8_t n=0;
    for (uint8_t i=0;i<s->limit;i++)
        if (s->v[i].env.stage!=ENV_IDLE || s->v[i].pending) ++n;
    return n;
}
int16_t synth_sample(Synth *s) {
    int32_t mix=0;
    for (uint8_t i=0;i<s->limit;i++) {
        Voice *v=&s->v[i];
        if (v->env.stage == ENV_IDLE) continue;
        int32_t sample=oscillator_sample(v->phase,v->wave,v->note);
        mix += (sample*(int32_t)(v->env.level >> 9))/32768;
        v->phase += v->increment; /* unsigned wrap is deliberate */
        envelope_tick(&v->env);
        if (v->env.stage==ENV_IDLE && v->pending) {
            uint8_t key=v->pending_key,note=v->pending_note,wave=v->pending_wave;
            uint32_t age=v->pending_age,attack=v->pending_attack;
            if (is_down(s,key) || s->hold) begin_voice(v,key,note,wave,attack,age);
            else v->pending=false;
        }
    }
    /* 4 voices each <=32760; /8 gives <=16380 peak (about -6 dBFS). */
    mix /= 8;
    if (mix > 32767) { ++s->clip_count; mix=32767; }
    if (mix < -32768) { ++s->clip_count; mix=-32768; }
    return (int16_t)mix;
}
