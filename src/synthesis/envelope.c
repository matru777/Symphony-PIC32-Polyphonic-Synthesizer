#include "synth.h"

uint32_t synth_frames(uint32_t ms) {
    /* Public range capped before multiplication. Round nearest frame. */
    if (ms > 2000u) ms = 2000u;
    uint32_t n = (ms * SYNTH_FS + 500u) / 1000u;
    return n ? n : 1u;
}

void envelope_start(Envelope *e, EnvStage stage, uint32_t duration) {
    if (duration == 0u) duration = 1u;
    if (duration > synth_frames(2000)) duration = synth_frames(2000);
    uint32_t distance = stage == ENV_ATTACK ? ENV_MAX - e->level : e->level;
    e->stage = stage;
    e->duration = duration;
    e->left = duration;
    e->step = distance / duration;
    e->remainder = distance % duration;
    e->error = 0;
}

void envelope_tick(Envelope *e) {
    if (e->stage == ENV_IDLE || e->stage == ENV_SUSTAIN || !e->left) return;
    uint32_t d = e->step;
    e->error += e->remainder;
    if (e->error >= e->duration) {
        ++d;
        e->error -= e->duration;
    }
    if (e->stage == ENV_ATTACK) e->level += d;
    else e->level -= d;
    if (--e->left == 0u) {
        if (e->stage == ENV_ATTACK) {
            e->level = ENV_MAX;
            e->stage = ENV_SUSTAIN;
        } else {
            e->level = 0;
            e->stage = ENV_IDLE;
        }
    }
}
