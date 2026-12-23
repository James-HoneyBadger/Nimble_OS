# Nimble/OS user guide

## MAX7219 edition

Hardware: UNO R3 compatible board with ATmega328P at 16 MHz, one 8 × 8 MAX7219 module, five female-to-male jumpers and USB cable. With power disconnected, use the input header marked VCC, GND, DIN, CS, CLK and connect them to 5V, GND, D11, D10, D13 respectively. Check labels rather than wire color. Do not connect 5V to VIN. The LCD shield should be disconnected when using this edition.

After uploading the verified MAX7219 firmware, the display starts a moving five-cell glider automatically. The USB serial console uses 9600 baud, 8 data bits, no parity, one stop bit. Send commands with a newline. Opening the serial port may reset the UNO. The console responds with READY after boot. To use the other applications with only the LED matrix, use the serial console; there is no keyboard or menu rendered on the 8 × 8 display.

| Command | Action |
|---|---|
| help / menu | List commands or applications |
| life / seed | Seed the glider, paused |
| block / blinker / edge / random | Choose another Life pattern, paused |
| run / pause / step | Start, pause or advance one generation |
| frame | Read the eight rows as 16 hex digits |
| speed 1 through speed 6 | Slowest to fastest (1000, 750, 500, 250, 125, 63 ms) |
| wrap 0 / wrap 1 | Select bounded or wrapping edges |
| settings / save | Display or save speed and wrapping in EEPROM |
| diag | Uptime, generation count and hardware profile |
| gpio | Read D2 input with internal pull-up |
| led 0 / led 1 | Control D13 LED in LCD edition only; reserved for MAX7219 clock |
| stopwatch start / stop / reset / status | Stopwatch in milliseconds |
| reaction start / reaction press | Wait for GO, then press; early responses are reported |
| memory start / memory 1 ... memory 4 | Memorize the sequence, wait for REPEAT, enter each digit |

The Life rules are B3/S23. Five glider cells move on an 8 × 8 grid. With wrap enabled, cells at opposite edges are neighbors; bounded mode treats cells outside the grid as dead.

## LCD edition

The v1.0.1 hardened LCD HEX was physically qualified on a conventional unbranded 1602 keypad shield. The display pin assignments are:

| UNO R3 | Shield connection |
|---|---|
| 5V / GND | 5V / GND |
| D4-D7 | D4-D7, LCD data |
| D8 | RS |
| D9 | Enable |
| A0 | Keypad analog input |
| D10 | Shield D10 through a 1 kΩ series resistor |

Use jumper wires with power disconnected; confirm all actual shield pin assignments. The hardened firmware configures D10 as a high-impedance input with no internal pull-up. The shield supplies its default backlight state. Some shield revisions have an unsafe direct-drive circuit; do not assume direct stacking is safe on unidentified shields. If the backlight does not illuminate, verify the shield schematic rather than driving D10 HIGH. The protected arrangement above is the configuration physically tested. Do not connect the MAX7219 at the same time.

UP/DOWN navigate, SELECT opens an application, LEFT returns. In Tessera, SELECT runs/pauses, RIGHT changes patterns, UP/DOWN change speed. Settings: UP/DOWN change speed, RIGHT toggles wrapping, SELECT saves. GPIO: SELECT toggles D13 LED. Stopwatch: SELECT starts/stops, RIGHT resets. Memory: RIGHT=1, UP=2, DOWN=3, LEFT=4 while entering the sequence. The serial console reports game results. Adjust the shield contrast potentiometer if needed.

## Upload a released HEX

Download the correct v1.0.1 HEX and SHA256SUMS.txt from the [release](https://github.com/James-HoneyBadger/Nimble_OS/releases/tag/v1.0.1). Verify the checksum before flashing. Disconnect the display and close serial applications. Confirm the board is a 16 MHz ATmega328P UNO R3 and identify its serial port. A standard UNO bootloader upload (replace PORT and FILE with your actual port and filename):

```sh
avrdude -c arduino -p atmega328p -P PORT -b 115200 -D -U flash:w:FILE:i
```

Require successful flash verification; do not force a signature mismatch. Power off before reconnecting the chosen display. Open the serial console at 9600 baud (8N1, newline) and confirm READY and the correct profile with diag. EEPROM settings are saved only by the explicit save command.

## Troubleshooting

- If matrix is blank, first check that it is wired to DIN, with 5V and GND correct and signal pins D11/D10/D13. Disconnect power before changing wiring. Verify the installed profile using `diag`.
- If no movement, try `life` then `run`.
- If the matrix stays fully lit, disconnect power and recheck the wiring. The qualified firmware exits display-test mode during initialization.
- The serial port must not be open in another terminal when uploading. Use the correct UNO R3 port and bootloader; do not erase or overwrite unrelated hardware.
