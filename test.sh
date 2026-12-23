#!/bin/bash
set -euo pipefail
for profile in lcd matrix; do
  flag=0
  if [ "$profile" = matrix ]; then flag=1; fi
  avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -DMATRIX=$flag -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections nimble.c max7219.c life.c -o "$profile.elf"
  avr-size "$profile.elf"
  avr-objcopy -O ihex -R .eeprom "$profile.elf" "$profile.hex"
done
cc -std=c11 -Wall -Wextra -Werror verify.c -o verify -lsimavr
for profile in lcd matrix; do
  timeout 90s ./verify "$profile.elf" "$profile"
done
sha256sum lcd.elf matrix.elf lcd.hex matrix.hex
