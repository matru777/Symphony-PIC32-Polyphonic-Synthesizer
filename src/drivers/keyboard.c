#include "platform.h"
#include "input.h"
volatile uint16_t diag_key_raw,diag_key_stable,diag_key_down,diag_key_up;
volatile uint32_t diag_key_events,diag_scans,diag_max_scan_ticks;
volatile uint32_t diag_max_active_voices;
static Debouncer keys;
static uint8_t row;
static bool selected,started;
static bool warmup_started;
static uint32_t warmup;
static uint32_t row_start,last_scan;
static uint16_t raw;

void keyboard_service(Synth *s,bool play,bool controls) {
    uint32_t now=clock_now();
    /* Give the COL_REF divider/100nF time to settle; no initial false edges. */
    if (!warmup_started) { warmup_started=true; warmup=now; return; }
    if (!started && !elapsed(now,warmup,MS(10))) return;
    if (!selected) {
        if (started && !elapsed(now,row_start,US(250))) return;
        row_select(row);
        row_start=now;
        selected=true; started=true;
        return;
    }
    if (!elapsed(now,row_start,US(100))) return;
    raw |= (uint16_t)((uint16_t)columns_read() << (4u*row));
    rows_idle(); selected=false;
    if (++row==4u) {
        row=0;
        uint16_t down,up;
        debounce_scan(&keys,raw,&down,&up);
        diag_key_raw=raw; diag_key_stable=keys.stable;
        if (down || up) { diag_key_down=down; diag_key_up=up; }
        diag_key_events=keys.transitions;
        if (diag_scans) {
            uint32_t duration=now-last_scan;
            if (duration>diag_max_scan_ticks) diag_max_scan_ticks=duration;
        }
        last_scan=now; ++diag_scans;
        if (play) {
            if (!controls) down &= 0x0fffu;
            synth_controls(s,down,up);
            if (down || up) {
                uint32_t count=synth_active_count(s);
                if (count>diag_max_active_voices) diag_max_active_voices=count;
            }
        }
        raw=0;
    }
}
