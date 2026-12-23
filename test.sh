#!/bin/bash
set -euo pipefail
# Keep source modules separate; feed a single translation unit to AVR-GCC
# for reproducible cross-module optimization. No generated C file is stored.
for profile in lcd matrix; do
  flag=0; if [ "$profile" = matrix ]; then flag=1; fi
  printf '#include "nimble.c"\n#include "max7219.c"\n#include "life.c"\n' |
    avr-gcc -x c -I. -std=gnu11 -mmcu=atmega328p -DF_CPU=16000000UL -DMATRIX="$flag" \
      -Os -Wall -Wextra -Werror -ffunction-sections -fdata-sections \
      -Wl,--gc-sections - -o "$profile.elf"
  avr-size --format=avr --mcu=atmega328p "$profile.elf"
  avr-objcopy -O ihex -R .eeprom "$profile.elf" "$profile.hex"
done
sha256sum lcd.hex matrix.hex
if [ "$#" -eq 1 ] && [ "$1" = --build-only ]; then exit 0; fi
cc -std=c11 -Wall -Wextra -Werror verify.c -o verify -lsimavr
cc -std=c11 -Wall -Wextra -Werror -Wno-unused-function verify_extended.c -o verify_extended -lsimavr
for profile in lcd matrix; do
  timeout 120s ./verify "$profile.elf" "$profile"
  timeout 120s ./verify_extended "$profile.elf" "$profile"
done
