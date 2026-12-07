#ifndef AUDIO_RING_H
#define AUDIO_RING_H
#include "synth.h"
/* Portable ownership policy. Each ring half is 128 32-bit DMA cells, each
 * cell carrying a 16-bit mono value duplicated by SPI2 AUDMONO. */
#define RING_HALF_BYTES (AUDIO_HALF * 4u)
#define RING_BYTES (2u * RING_HALF_BYTES)
#define RING_GUARD_BYTES (32u * 4u)
enum { RING_EVENT_HALF=1, RING_EVENT_FULL=2 };
typedef struct {
    uint8_t expected;
    int8_t writing; /* -1 when no refill in progress */
} RingState;
void ring_reset(RingState *r);
bool ring_begin(RingState *r,uint8_t events);
bool ring_safe_to_copy(const RingState *r,uint32_t pointer,uint8_t events);
void ring_finish(RingState *r);
#endif
