# Nimble/OS

<!-- hbu-portfolio-badges -->
[![Release](https://img.shields.io/github/v/release/James-HoneyBadger/Nimble_OS?include_prereleases)](https://github.com/James-HoneyBadger/Nimble_OS/releases) [![License](https://img.shields.io/github/license/James-HoneyBadger/Nimble_OS)](https://github.com/James-HoneyBadger/Nimble_OS/blob/main/LICENSE)
<!-- /hbu-portfolio-badges -->

[Project Wiki](https://github.com/James-HoneyBadger/Nimble_OS/wiki)

A small bare-metal operating environment for the ATmega328P (Arduino UNO R3 compatible, 16 MHz). Written in C and compiled with AVR-GCC. No Arduino framework or MicroPython runtime.

Nimble/OS includes TesseraGrid Nano, an 8 × 8 Conway's Game of Life implementation, and a USB serial command console. The MAX7219 edition automatically runs a glider on startup. The separate LCD edition supports a conventional 1602 keypad shield with a protected D10 backlight connection. Both profiles have passed documented physical tests on the specified hardware.

## Hardware demonstration — TesseraGrid Nano

https://github.com/user-attachments/assets/ea119dcc-7d1b-4dc5-b7ee-d24c7d458feb

12 seconds of Conway's Game of Life running on the physical UNO R3 and MAX7219. Trimmed from the owner's original recording; no stabilization, filters or interpolation.

[Download the original MP4](https://github.com/James-HoneyBadger/Nimble_OS/releases/download/v1.0.1/Nimble-OS-TesseraGrid-Nano-Original-Demo.mp4) · [Watch on the website](https://james-honeybadger.github.io/#tesseragrid-nano)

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

## Hardware qualification - v1.0.1

Both exact released HEX images passed AVR-GCC cross-compilation and simavr qualification. James confirmed actual UNO R3 flash verification, application and Life tests, EEPROM persistence, 30-minute endurance and three cold starts for each current profile. MAX7219: ELEGOO Dot Matrix Module V02. LCD: a conventional unbranded 1602 keypad shield wired with a 1 kΩ series resistor on D10. The hardened LCD firmware leaves D10 high impedance with no pull-up; verify shield circuitry before direct attachment. Universal shield compatibility is not claimed.

| Profile | Application flash | Static SRAM |
|---|---:|---:|
| MAX7219 | 4,484 bytes | 128 bytes |
| LCD | 6,454 bytes | 132 bytes |

Static SRAM excludes the runtime stack. The Life board and next-generation buffer use eight bytes each. See [v1.0.1 qualification](docs/qualification-1.0.1.md) and the [latest release](https://github.com/James-HoneyBadger/Nimble_OS/releases/tag/v1.0.1).

This is a reconstructed implementation; the original compiled LCD firmware was preserved privately, and exact feature parity with unavailable original source cannot be claimed.

## Get started

See [user guide](docs/user-guide.md), [build and testing](docs/build.md), and [v1.0.1 release notes](docs/release-1.0.1.md).

[MIT license](LICENSE) for original project source, copyright (c) 2026 James Temple. See [NOTICE.md](NOTICE.md) for historical attribution. See [third-party notices](THIRD_PARTY_NOTICES.txt) for the compiled firmware's toolchain/runtime components.

An independent personal open-source project maintained by [James-HoneyBadger](https://github.com/James-HoneyBadger). No support SLA.

## Community

Join the [Honey Badger Universe Discord](https://discord.gg/Vu2sq8WYbN) for informal project discussion. Please use GitHub for reproducible bug reports and source changes.
