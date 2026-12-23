# Qualification record — December 22, 2026

Source revision: 06e0ec65c4d946e0b057d0bbac107f2eb05651ef.
Host: Acer Debian 13 x86-64, AVR-GCC 14.2.0, avr-libc 2.2.1, simavr 1.6; physical programming and serial check performed from Apple silicon macOS.

## Emulation

| Profile | Checks | Failures |
|---|---:|---:|
| LCD | 49 | 0 |
| MAX7219 | 48 | 0 |
| Total | 97 | 0 |

Both compiled firmware images were executed on an emulated ATmega328P at 16 MHz. Tests covered startup, console, seven known application functions, GPIO and D13 reservation, Life glider/still life/oscillator/wrapped and bounded edges, invalid input, EEPROM reset retention, memory-game correct and incorrect input, reaction timing, stopwatch, LCD keypad and custom glyph graphics, MAX7219 command framing and register contents. Each profile survived 30 simulated seconds at the fastest Life speed. No failures were observed.

## Physical MAX7219 verification

Board: ELEGOO UNO R3. Chip signature: 0x1e950f (ATmega328P). Five wires to one ELEGOO MAX7219 8 × 8 LED matrix. A transfer SHA-256 was verified against the emulator candidate.

- Two independent 32 KiB flash reads agreed and were retained privately before programming.
- Bootloader programmed 4,418 bytes and verified them.
- Independent post-programming flash readback matched all 4,418 Intel HEX data bytes.
- Serial boot banner: Nimble/OS MAX7219, READY.
- Live diagnostics reported generation 2 followed by generation 4, with corresponding different 8-byte framebuffer values.
- Owner-provided video visibly showed a moving five-cell glider on the actual display, confirming physical pixel operation. The owner approved a stabilized 12-second excerpt from a second hardware recording for distribution as the v1.0.0 release asset `Nimble-OS-TesseraGrid-Nano-Hardware-Demo.mp4`. It demonstrates visible output, not exhaustive physical testing. The original recording remains unchanged.

This establishes physical boot, serial operation, advancing Life and visible matrix output. It does not establish full electrical characterization, arbitrary shield compatibility or physical LCD qualification. Original firmware source was unavailable; this is a reconstruction preserving the known menu applications, not a bit-for-bit replacement.

## Firmware hashes

MAX7219 HEX: 9cac367a63441638387d84b6925aef21a25d9f94d79368376c073a96db4f3e62
LCD HEX (emulator only): ed01f428303048e4036dc90332b028232a61e2fda7330f063bf818d736058d1a

MAX7219 ELF: 174d4ad531e9033c47acbe77b0449d29060539188785d56119bb7326311095d9
LCD ELF: 7c67a445555983bdd0aaeec9e489692d99ad39b85ac17ffa6f92b21deae6f26d

Hardware demonstration MP4 SHA-256: a1616d5543c76a5a293c5b4217c2897745dfc43f84f69683d87f64e10b998d14
