# Nimble/OS 1.0.0

First official release, featuring TesseraGrid Nano on the Arduino UNO R3 and MAX7219 LED module. Written in native C for ATmega328P at 16 MHz.

- Automatic 8 × 8 Life animation, selectable patterns, wrap, speed and stepping.
- USB serial console and seven known reconstructed applications.
- 97 emulator checks passed; physical MAX7219 image verified through flash readback, serial boot and visible moving glider.
- LCD profile included in source as emulator-qualified development functionality, not a physically qualified release image.

The firmware runs independently of any Arduino framework or MicroPython interpreter. The original compiled firmware remains privately backed up. MIT license for project source; see third-party runtime notices. No warranty or support SLA.

## Release assets

- `Nimble-OS-1.0.0-MAX7219-UNO-R3.hex` — exact physically verified MAX7219 image; use the wiring and instructions in the [user guide](user-guide.md).
- `Nimble-OS-TesseraGrid-Nano-Hardware-Demo.mp4` — stabilized 12-second recording of the physical setup, approved by the owner for distribution.
- `SHA256SUMS.txt` — SHA-256 checksums for the firmware and demonstration video.
- GitHub-generated source archives — full C firmware, emulator harness, MIT license, build instructions, user guide and qualification record.

TesseraGrid Nano runs Conway's Game of Life on 64 physical pixels, with an 8-byte board and an 8-byte next-generation buffer. The Arduino UNO R3 has 2 KiB SRAM.

This is a personal open-source release maintained by James-HoneyBadger, not a commercial release or a claim of exhaustive physical testing. Existing copyright and third-party notices are preserved.
