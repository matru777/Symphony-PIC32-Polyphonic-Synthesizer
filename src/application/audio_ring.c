#include "audio_ring.h"
void ring_reset(RingState *r) {
    r->expected=RING_EVENT_HALF; r->writing=-1;
}
bool ring_begin(RingState *r,uint8_t events) {
    if (!events || events!=r->expected || r->writing!=-1) return false;
    r->writing=events==RING_EVENT_HALF ? 0 : 1;
    r->expected=events==RING_EVENT_HALF ? RING_EVENT_FULL : RING_EVENT_HALF;
    return true;
}
bool ring_safe_to_copy(const RingState *r,uint32_t p,uint8_t events) {
    /* New boundary while filling: never commit stale data. Pointer can read
     * RING_BYTES at the block boundary, interpreted as start of next cycle. */
    if (p==RING_BYTES) p=0;
    if (events || (p&3u)) return false;
    if (r->writing==0)
        return p>=RING_HALF_BYTES && p<=RING_BYTES-RING_GUARD_BYTES;
    if (r->writing==1)
        return p<=RING_HALF_BYTES-RING_GUARD_BYTES;
    return false;
}
void ring_finish(RingState *r) { r->writing=-1; }
