#ifndef FIRMWARE_CONFIG_H
#define FIRMWARE_CONFIG_H
/* Override via -DSYMPHONY_STAGE=N in MPLAB or the Windows build script. */
#ifndef SYMPHONY_STAGE
#define SYMPHONY_STAGE 1
#endif
#if SYMPHONY_STAGE < 1 || SYMPHONY_STAGE > 11
#error SYMPHONY_STAGE must be 1 through 11.
#endif
#if SYMPHONY_STAGE==1
#define SYSCLK_HZ 8000000u
#else
#define SYSCLK_HZ 40000000u
#endif
#define PBCLK_HZ SYSCLK_HZ
#define CORE_TICKS_PER_US (SYSCLK_HZ/2000000u)
#define US(x) ((uint32_t)(x)*CORE_TICKS_PER_US)
#define MS(x) US((uint32_t)(x)*1000u)
#define SPI2_BRG_VALUE 19u
#ifndef SYMPHONY_POLL_AUDIO
#define SYMPHONY_POLL_AUDIO 0
#endif
/* Acknowledge inspected CAD mapping in build-only mode. Physical release gate
 * remains separate: no HEX from this package should be programmed before
 * actual Rev K schematic, pad mapping & electrical checks pass. */
#if !defined(BOARD_MAP_REVIEWED) || BOARD_MAP_REVIEWED != 1
#error Define BOARD_MAP_REVIEWED=1 after reading docs/BOARD_PIN_CONTRACT.md. Physical board checks are separate.
#endif
#endif
