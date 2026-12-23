# Nimble/OS 1.0.0

First official release candidate, featuring TesseraGrid Nano on the Arduino UNO R3 and MAX7219 LED module. Written in native C for ATmega328P at 16 MHz.

- Automatic 8 × 8 Life animation, selectable patterns, wrap, speed and stepping.
- USB serial console and seven known reconstructed applications.
- 97 emulator checks passed; physical MAX7219 image verified through flash readback, serial boot and visible moving glider.
- LCD profile included in source as emulator-qualified development functionality, not a physically qualified release image.

The firmware runs independently of any Arduino framework or MicroPython interpreter. The original compiled firmware remains privately backed up. MIT license for project source; see third-party runtime notices. No warranty or support SLA.

This draft release is not a commercial release or a claim of exhaustive physical testing.
