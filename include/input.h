#ifndef SYMPHONY_INPUT_H
#define SYMPHONY_INPUT_H
#include <stdint.h>
#include <stdbool.h>
#define KEY_DEBOUNCE_MS 10u
typedef struct {
    uint16_t stable, raw;
    uint8_t streak[16];
    uint32_t transitions;
} Debouncer;
typedef struct { uint32_t q8; bool valid; } PotFilter;
void debounce_scan(Debouncer *d, uint16_t raw, uint16_t *down, uint16_t *up);
uint16_t pot_filter(PotFilter *f, uint16_t raw);
#endif
