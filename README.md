# Nimble/OS reconstructed development candidate
Original LCD binary remains independently archived; this is a new implementation, not recovered source. Known menu apps: Tessera, Reaction, Memory, Diagnostics, GPIO, Stopwatch and Settings. Both profiles share the new Life engine and serial command shell at 9600 8N1. The MAX7219 profile uses D10 CS, D11 DIN, D13 CLK, defaults to low-intensity automatic TesseraGrid Nano, and reserves D13. The LCD profile uses the conventional 1602 keypad shield wiring (RS D8, E D9, D4-D7, A0 keypad, D10 backlight); this wiring is an assumption to verify against the original shield. Do not connect both profiles simultaneously. No physical test or exact behavior equivalence claimed.

## Emulator qualification
After a new source-bound HBU preflight, run:
```
hb-dev-job Nimble-OS-Reconstruction --check
hb-dev-job Nimble-OS-Reconstruction bash test.sh
```
Tests run exact compiled AVR machine code on simavr at 16 MHz; UART, LCD GPIO and keypad analog input, MAX7219 virtual register decoder, Life edge cases, EEPROM, timing and command recovery are covered. Physical module orientation, LCD wiring, brightness/current, USB and real-device timing remain hardware-only checks. The serial shell remains available in both builds at 9600 baud. In matrix mode the Life simulation starts automatically. Commands: help, menu, life, block, blinker, edge, random, run, pause, step, frame, speed 1..6, wrap 0/1, save, settings, stopwatch start/stop/reset/status, gpio, led 0/1 (LCD only), diag, reaction start/press, memory start/1..4.
