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

## LCD development edition

The reconstructed LCD profile assumes a conventional 1602 keypad shield: RS D8, enable D9, data D4-D7, backlight D10, keypad A0. The firmware uses UP/DOWN to navigate, SELECT to enter, LEFT to return; individual apps use appropriate controls. In Tessera, SELECT runs/pauses, RIGHT changes patterns, UP/DOWN change speed. Settings: UP/DOWN change speed, RIGHT toggles wrapping, SELECT saves. GPIO: SELECT toggles the D13 LED. Stopwatch: SELECT starts/stops, RIGHT resets. Memory uses the direction keys for its sequence.

Physical LCD pinout and behavior are not yet qualified. Do not flash this build expecting the matrix to operate.

## Troubleshooting

- If matrix is blank, first check that it is wired to DIN, with 5V and GND correct and signal pins D11/D10/D13. Disconnect power before changing wiring. Verify the installed profile using `diag`.
- If no movement, try `life` then `run`.
- If the matrix stays fully lit, disconnect power and recheck the wiring. The qualified firmware exits display-test mode during initialization.
- The serial port must not be open in another terminal when uploading. Use the correct UNO R3 port and bootloader; do not erase or overwrite unrelated hardware.
