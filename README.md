# Nimble/OS

A small bare-metal operating environment for the ATmega328P (Arduino UNO R3 compatible, 16 MHz). Written in C and compiled with AVR-GCC. No Arduino framework or MicroPython runtime.

Nimble/OS includes TesseraGrid Nano, an 8 × 8 Conway's Game of Life implementation, and a USB serial command console. The MAX7219 edition automatically runs a glider on startup. The separate LCD edition supports a conventional 1602 keypad shield; it has been qualified in the emulator but its reconstructed hardware profile has not yet been tested on a physical LCD shield.

## What's included

- TesseraGrid Nano: glider, still life, oscillator, random and edge patterns; run, pause, step and speed controls; selectable wrapping.
- Reaction timer, sequence memory game, stopwatch, GPIO, diagnostics and EEPROM-backed settings.
- MAX7219 driver using direct AVR GPIO registers; LCD edition using eight custom glyphs to represent the 8 × 8 board.
- Native AVR build and simavr verification harness.

## Hardware

| MAX7219 input | UNO R3 |
|---|---|
| VCC | 5V |
| GND | GND |
| DIN | D11 |
| CS | D10 |
| CLK | D13 |

Use the **DIN** side of the module. Disconnect power before changing wiring. Do not connect both display profiles simultaneously: D13 is reserved for matrix clock and D10 for chip select in MAX7219 mode.

## Qualification

The tested firmware source revision is `06e0ec65c4d946e0b057d0bbac107f2eb05651ef`. On December 22, 2026, all **97 simavr checks** passed (49 LCD, 48 MAX7219); the exact MAX7219 image was flashed and independently read back on a physical ELEGOO UNO R3. USB serial diagnostics confirmed advancing generations, and a physical recording confirmed moving LEDs. This is a reconstructed implementation; the original compiled LCD firmware was preserved privately, but exact feature parity with unavailable original source cannot be claimed.

MAX7219 application flash: 4,418 bytes. AVR SRAM budget: 2 KiB, with an 8-byte Life board and 8-byte next-generation buffer. See [qualification details](docs/qualification.md).

## Hardware demonstration

[Watch the stabilized 12-second TesseraGrid Nano demo](https://github.com/James-HoneyBadger/Nimble_OS/releases/tag/v1.0.0) (MP4 release asset). Recorded on the physical UNO R3 and MAX7219; trimmed from the owner’s recording and stabilized with a fixed crop.

## Get started

See [user guide](docs/user-guide.md), [build and testing](docs/build.md), and [release notes](docs/release-1.0.0.md).

MIT license for original project source. See [third-party notices](THIRD_PARTY_NOTICES.txt) for the compiled firmware's toolchain/runtime components.

An independent personal open-source project maintained by [James-HoneyBadger](https://github.com/James-HoneyBadger). No support SLA.
