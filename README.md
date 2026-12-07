# Symphony: PIC32 Polyphonic Music Synthesizer

Electronics System Design Laboratory, IIT Bhubaneswar

## Project overview

Symphony is a digital music synthesizer designed using a PIC32 microcontroller on a custom PCB. It uses a 4 × 4 keyboard to select musical notes and control functions. The microcontroller generates the audio samples and sends them through I²S to an amplifier module connected to a speaker.

## Hardware

| Component | Purpose |
| --- | --- |
| PIC32MX250F128B | Key scanning, signal generation and audio processing |
| MCP6544 | Conditioning the four keyboard column signals |
| 16 keys and 1N4148 diodes | Keyboard matrix with isolation between keys |
| Two potentiometers | Attack and release control |
| MAX98357A | I²S audio DAC and class-D amplifier |
| LD1117V33 | 3.3 V supply for the microcontroller and logic |
| PICkit 3 | Programming the microcontroller through ICSP |

The final Rev K PCB is a two-layer, 150 × 100 mm board. The schematic and layout can be opened using [the KiCad project](hardware/RevK/Symphony_RevK.kicad_pro). The accompanying symbol and footprint libraries are required for editing the design.

## Working principle

The keys are arranged in a matrix of four rows and four columns. The PIC32 scans each row and reads the column comparator outputs to detect key presses. Software debounce removes repeated transitions caused by mechanical switches. The two potentiometers are sampled using the ADC.

Audio is generated using direct digital synthesis (DDS). The note frequency determines the phase increment and a waveform lookup table produces the corresponding samples. An attack/release envelope controls the amplitude. Up to four voices can be mixed to produce chords. The audio samples are sent to the MAX98357A through SPI2 configured in I²S mode, using DMA for continuous transfer. The intended sample rate is 31.25 kHz with 16-bit samples.

## Keyboard controls

| C | C# | D | D# |
| --- | --- | --- | --- |
| E | F | F# | G |
| G# | A | A# | B |
| OCT− | OCT+ | WAVE | HOLD |

- OCT− and OCT+: decrease or increase the octave.
- WAVE: select sine, triangle, square or sawtooth.
- HOLD: sustain the active notes after releasing the keys.
- The two potentiometers adjust the attack and release times.

## Firmware files

| Directory | Contents |
| --- | --- |
| `src/main.c` | Main application loop |
| `src/system/` | Clock, GPIO and MCU configuration |
| `src/drivers/` | Keyboard, ADC, I²S and DMA drivers |
| `src/synthesis/` | Oscillator, waveform tables, envelope and voice generation |
| `src/application/` | Controls and audio buffer management |
| `include/` | Firmware configuration and header files |

## Firmware configuration and programming

Target device: PIC32MX250F128B. The firmware is written in embedded C for MPLAB XC32 v6.00. Add the C files under `src/` and the `include/` directory to the compiler's include paths. Use the PIC32MX device family pack (1.7.380) and select the correct device. The code supports staged hardware bring-up; `SYMPHONY_STAGE=11` selects the complete synthesizer application. Stage 1 selects the LED diagnostic. Define `BOARD_MAP_REVIEWED=1` after checking the schematic and physical board pin mapping.

| Signal | PIC32 pin function |
| --- | --- |
| Keyboard rows 0–3 | RB4, RA4, RB7, RB8 |
| Keyboard columns 0–3 | RB0, RB1, RB2, RB3 |
| Attack / release | RA0 / AN0, RA1 / AN1 |
| I²S BCLK / LRCLK / DATA | RB15, RB9, RB5 |
| ICSP data / clock | RB10 / PGED2, RB11 / PGEC2 |
| Status LED | RB13 |

Program the board using PICkit 3 and MPLAB IPE 6.20 after verifying supply voltages, ICSP connections and target detection. Verify the diagnostic stages before enabling the complete application. The initial LED test was reported successful; the included files are the available integrated firmware source, and do not include a recorded full hardware audio test.

The supplied hardware design includes local KiCad library definitions. Some definitions are derived from the standard KiCad libraries; see the [KiCad library licensing guidance](https://www.kicad.org/libraries/license/).
