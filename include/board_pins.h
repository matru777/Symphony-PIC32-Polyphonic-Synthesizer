#ifndef BOARD_PINS_H
#define BOARD_PINS_H
/* Native Rev K schematic and PCB agree with Rev I on all 203 electrical
 * ref/pin net assignments. Physical continuity and polarity still mandatory. */
#define BIT(n) (1u << (n))
#define COL_MASK (BIT(0)|BIT(1)|BIT(2)|BIT(3))
#define ROW0_B BIT(4)
#define ROW1_A BIT(4)
#define ROW2_B BIT(7)
#define ROW3_B BIT(8)
#define ROWS_B (ROW0_B|ROW2_B|ROW3_B)
#define LED_B BIT(13)
#define AUDIO_B (BIT(5)|BIT(9)|BIT(15))
#define PPS_SDO2 4u
#define PPS_SS2 4u
#define SPI2_TX_IRQ 52u
#define ADC_ATTACK_CHANNEL 0u
#define ADC_RELEASE_CHANNEL 1u
#ifndef POT_REVERSE
#define POT_REVERSE 1 /* Rev K CAD: pad 1=3.3V, pad 3=GND; confirm fitted part. */
#endif
#endif
