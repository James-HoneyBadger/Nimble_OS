# Nimble/OS v1.0.1 qualification - December 23, 2026

Host: Acer Debian 13 x86-64, AVR-GCC 14.2.0, avr-libc 2.2.1, simavr 1.6. Both separate-source builds produced HEX bytes identical to the physically qualified images. Flash excludes bootloader; static SRAM excludes stack.

| Profile | Flash | Static SRAM | SHA-256 (Intel HEX) |
|---|---:|---:|---|
| MAX7219 | 4,484 B | 128 B | 8eca5d8b5a9318623834735b0410d1c305f6617690c0af28a78579a0afd762cf |
| Hardened LCD | 6,454 B | 132 B | 2e3de1b311fd6587f009ce9485204bf4a6d8ebdd1a0a7ec65b01f97465548529 |

## Simulator evidence

The MAX7219 image passed 97 checks (48 base, 49 extended). The final LCD image passed 104 positive checks (51 base, 51 extended, 2 dedicated startup). It had zero D10 direction/output violations across 45,376 register notifications over startup and two full suites. A negative-control run with the preceding LCD firmware detected 305 violations among 307 notifications. The invalid-clock build was rejected as intended.

Tests cover the serial command protocol, Life patterns and wrapping, six generation speeds, no premature generation on RUN, applications, keypad/LCD glyphs, MAX7219 register transfers, EEPROM retention, serial editing and fastest-speed endurance. These are emulator observations; they are not electrical measurements.

## Physical tests (owner-confirmed)

James flashed and verified the exact images with AVRDUDE on the Mac Studio. On the UNO R3, he confirmed:

| Check | MAX7219 | Hardened LCD |
|---|---|---|
| Upload/readback and boot | Pass | Pass |
| Display and all applicable application tests | Pass | Pass |
| Life patterns, wrapping, speeds and serial console | Pass | Pass |
| Settings persistence across reset | Pass | Pass |
| 30-minute fastest-speed endurance | Pass | Pass |
| Three cold boots | Pass | Pass |
| Protected D10 backlight | Not applicable | Pass |

Hardware: Arduino UNO R3/ATmega328P, ELEGOO MAX7219 Dot Matrix Module V02, and a conventional unbranded 1602 LCD keypad shield tested via jumper wires with a 1 kΩ series resistor on D10. The LCD firmware leaves D10 as input without pull-up. No claim of universal shield compatibility, safe direct stacking on unverified shields, or electrical characterization is made.

The preserved stabilized video was recorded for v1.0.0; it illustrates the physical matrix demo and is not evidence of every v1.0.1 check. Original qualification history: [v1.0.0 record](qualification.md).
