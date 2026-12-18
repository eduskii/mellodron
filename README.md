# mellodron

*A tape-inspired ambient instrument for the M-VAVE FM-1*

mellodron brings three tape-inspired instruments, Layer, LO-FI, variable tape speed, four delays, four reverbs, separate Freeze controls, an arpeggiator and a 16-step sequencer to the FM-1. It supports 16 factory and 16 user presets, MODEL D and M400 IVORY themes, USB MIDI, TRS MIDI input and stereo USB Audio.

Version **v1.0.1** is the stable release. It corrects the direction of the Layer Mix cursor. The original GRAIN engine is included.

## Download and install

Download `mellodron-v1.0.1.fwsc` from the [GitHub v1.0.1 release](https://github.com/eduskii/mellodron/releases/tag/v1.0.1). The same release provides the matching source archive and SHA-256 checksums. Follow [INSTALLATION.md](INSTALLATION.md) before updating the device; the package does not update the bootloader.

For the controls, see the [PDF user manual](mellodron-v1.0.1-user-manual.pdf) or [quick reference](QUICK_REFERENCE.md).

| MODEL D | M400 IVORY |
| --- | --- |
| ![MODEL D, HOME](screenshots/model-d-home.png) | ![M400 IVORY, HOME](screenshots/ivory-home.png) |

## Source and build

The project source is provided under **GPL-3.0-only**. The repository and matching source archive include the generated sample-bank data used by the v1.0.1 firmware. See [BUILDING.md](BUILDING.md), [LICENSING.md](LICENSING.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for build inputs, attribution and the separate terms applying to the recordings.

The project FM-1 with Puya P25Q80 (JEDEC `0x856014`) was physically tested. UC25HQ80 (`0xB36014`) is handled by the firmware but has not been physically validated with v1.0.1.

Based on FMEL-1 by Antonio Altea and contributors. FLUTE, STRINGS and CHOIR recordings are by Bernie Kornowicz (Taijiguy), originally published through Leisureland.

mellodron is an independent project and is not affiliated with or endorsed by M-VAVE, Mellotron or Streetly Electronics.
