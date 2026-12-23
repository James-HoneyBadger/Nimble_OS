# Build and emulator qualification

Use Debian 13 or an equivalent AVR toolchain. Required packages: gcc-avr, avr-libc, binutils-avr, simavr, libsimavr-dev, and a native C compiler. Qualified versions: AVR-GCC 14.2.0, avr-libc 2.2.1, simavr 1.6.

Run:
```sh
bash test.sh
```

The script builds both AVR profiles at 16 MHz from the separate C modules, feeding one translation unit to AVR-GCC for reproducible optimization; no amalgamated C file is stored. It builds with warnings treated as errors, creates `matrix.hex` and `lcd.hex`, then executes both base and extended simulator harnesses on both ELF files on the simavr ATmega328P emulator with a virtual MAX7219 register decoder, LCD GPIO and analog keypad model, and UART tests. It also checks settings retention, all six speed intervals, command editing, scheduler startup, 30 simulated seconds of fastest-speed Life per profile, and LCD D10 direction/output state. It emits SHA-256 hashes of the exact binaries. No physical device is accessed. Generated artifacts and logs are ignored by Git.

Build both firmware HEX files without running simavr:

```sh
bash test.sh --build-only
```

Expected v1.0.1 SHA-256:

- matrix.hex: 8eca5d8b5a9318623834735b0410d1c305f6617690c0af28a78579a0afd762cf
- lcd.hex: 2e3de1b311fd6587f009ce9485204bf4a6d8ebdd1a0a7ec65b01f97465548529

The Acer build reproduced both exact physically qualified HEX files using the stated toolchain. Other compiler/linker versions may produce different bytes. Use Arduino UNO-compatible bootloader upload tooling; verify the target board, port and image hash before writing. Back up the prior firmware when possible. A typical avrdude upload uses ATmega328P, Arduino bootloader protocol and 115200 baud; actual port and programmer configuration are platform-specific. Do not override a device signature mismatch.
