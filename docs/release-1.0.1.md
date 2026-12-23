# Nimble/OS 1.0.1 - Hardware-qualified maintenance release

Both Arduino UNO R3 profiles are now physically qualified on the tested hardware.

- TesseraGrid Nano: 8 × 8 Conway's Game of Life, 8-byte board, selectable patterns, wrapping and six speeds.
- AVR flash-resident strings and lookup tables; corrected generation scheduling; hardened LCD backlight initialization (D10 high impedance, no pull-up).
- MAX7219 and LCD exact HEX images reproduced from the repository's separate C modules.
- All 97 MAX7219 and 104 hardened LCD simulator checks passed. James confirmed physical flash verification, functional tests, EEPROM persistence, 30-minute endurance and three cold boots on both final profiles.
- LCD testing used a conventional unbranded 1602 keypad shield with a 1 kΩ resistor in series with D10. Do not assume direct stacking is safe for unverified shields; follow the [user guide](user-guide.md).

## Downloads

- Nimble-OS-1.0.1-MAX7219-UNO-R3.hex (4,484 bytes application flash)
- Nimble-OS-1.0.1-LCD-UNO-R3.hex (6,454 bytes application flash)
- Nimble-OS-TesseraGrid-Nano-Hardware-Demo.mp4 (original stabilized 12-second physical demo, retained)
- SHA256SUMS.txt
- LICENSE and THIRD_PARTY_NOTICES.txt

The initial [1.0.0 release](https://github.com/James-HoneyBadger/Nimble_OS/releases/tag/v1.0.0) remains available with its original assets and source tag. See [qualification record](qualification-1.0.1.md), [build instructions](build.md) and [user guide](user-guide.md).

MIT license for project source. Personal open-source workshop project; no warranty or support SLA. No Arduino framework or MicroPython runtime.
