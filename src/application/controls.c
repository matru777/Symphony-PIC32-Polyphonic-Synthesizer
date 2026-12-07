#include "synth.h"
#include "input.h"

/* Rev K native silkscreen: SW13 OCT-, SW14 OCT+, SW15 WAVE, SW16 HOLD. */
void synth_controls(Synth *s, uint16_t down, uint16_t up) {
    for (uint8_t k=0;k<12;k++) if (up & (1u<<k)) synth_note_off(s,k);
    if ((down & (1u<<12)) && s->octave>0) --s->octave;
    if ((down & (1u<<13)) && s->octave<SYNTH_OCTAVES-1) ++s->octave;
    if (down & (1u<<14)) s->wave=(uint8_t)((s->wave+1u)%WAVE_COUNT);
    if (down & (1u<<15)) synth_hold(s,!s->hold);
    for (uint8_t k=0;k<12;k++) if (down & (1u<<k)) synth_note_on(s,k);
}
void debounce_scan(Debouncer *d,uint16_t raw,uint16_t *down,uint16_t *up) {
    *down=0; *up=0; d->raw=raw;
    for (uint8_t k=0;k<16;k++) {
        uint16_t bit=(uint16_t)(1u<<k);
        bool is=(raw&bit)!=0, was=(d->stable&bit)!=0;
        if (is==was) d->streak[k]=0;
        else if (++d->streak[k] >= KEY_DEBOUNCE_MS) {
            d->streak[k]=0; ++d->transitions;
            if (is) { d->stable |= bit; *down |= bit; }
            else { d->stable &= (uint16_t)~bit; *up |= bit; }
        }
    }
}
uint16_t pot_filter(PotFilter *f,uint16_t raw) {
    if (raw>1023) raw=1023;
    uint32_t q=(uint32_t)raw<<8;
    if (!f->valid) { f->q8=q; f->valid=true; }
    else {
        int32_t diff=(int32_t)q-(int32_t)f->q8;
        f->q8=(uint32_t)((int32_t)f->q8+diff/8);
    }
    return (uint16_t)((f->q8+128u)>>8);
}
