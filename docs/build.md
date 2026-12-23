# Build and emulator qualification

Use Debian 13 or an equivalent AVR toolchain. Required packages: gcc-avr, avr-libc, binutils-avr, simavr, libsimavr-dev, and a native C compiler. Qualified versions: AVR-GCC 14.2.0, avr-libc 2.2.1, simavr 1.6.

Run:
```sh
bash test.sh
```

The script builds both AVR profiles at 16 MHz with warnings treated as errors, creates `matrix.hex` and `lcd.hex`, then executes both ELF files on the simavr ATmega328P emulator with a virtual MAX7219 register decoder, LCD GPIO and analog keypad model, and UART tests. It also checks settings retention and 30 simulated seconds of fastest-speed Life per profile. It emits SHA-256 hashes of the exact binaries. No physical device is accessed. Generated artifacts and logs are ignored by Git.

Firmware can be built without simavr for a single profile:
```sh
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -DMATRIX=1 -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections nimble.c max7219.c life.c -o matrix.elf
avr-objcopy -O ihex -R .eeprom matrix.elf matrix.hex
```
Use MATRIX=0 for LCD. Use Arduino UNO-compatible bootloader upload tooling; verify the target board, port and image hash before writing. Back up the prior firmware when possible. A typical avrdude upload uses ATmega328P, Arduino bootloader protocol and 115200 baud; actual port and programmer configuration are platform-specific. Do not override a device signature mismatch.
