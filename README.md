# A777EMU

A boot-first emulator project targeting the Samsung SGH-A777.

## Target

- SoC: Qualcomm MSM6260
- CPU: ARM926EJ-S, reported at 225 MHz
- Platform: Samsung Handset Platform (REX OS-based)
- Display: 176 x 220 TFT

These are currently documented target facts, not a complete hardware specification. In particular, the physical RAM/flash sizes, boot ROM, memory map, and peripheral register map are not yet established.

## First milestone

Run the real device firmware far enough to observe its earliest boot behavior. The project prioritizes CPU execution, memory mapping, and firmware loading over a cosmetic phone interface.

## Development approach

- C++ emulator core
- Reproducible builds through GitHub Actions
- No requirement to install Python locally
- Add hardware devices only as firmware execution requires them

## Current status

Repository initialized. No firmware is included. Firmware images must be supplied by the user and should not be committed unless redistribution is authorized.
