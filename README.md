# mellodron

*A tape-inspired ambient instrument for the M-VAVE FM-1*

mellodron brings three tape-inspired instruments, Layer, LO-FI, variable tape speed, four delays, four reverbs, separate Freeze controls, an arpeggiator and a 16-step sequencer to the FM-1. It supports 16 factory and 16 user presets, MODEL D and M400 IVORY themes, USB MIDI, TRS MIDI input and stereo USB Audio.

The first public source release is v1.0.1. The 1.0.1 patch corrects the direction of the Layer Mix cursor. The original granular delay is the one included in this series.

## Get started

The [v1.0.1 release](https://github.com/eduskii/mellodron/releases/tag/v1.0.1) currently provides the source and PDF manual. It does not include an installable `.fwsc` download. To run it on an FM-1, follow the [local build instructions](BUILDING.md), then the [installation and recovery guide](INSTALLATION.md).

If you are looking for the controls first, open the [PDF manual](mellodron-v1.0.1-user-manual.pdf) or [quick reference](QUICK_REFERENCE.md).

[User manual](USER_MANUAL.md) · [PDF manual](mellodron-v1.0.1-user-manual.pdf) · [Quick reference](QUICK_REFERENCE.md) · [Installation and compatibility](INSTALLATION.md) · [Build from source](BUILDING.md) · [Changes](CHANGELOG.md)

| MODEL D | M400 IVORY |
| --- | --- |
| ![MODEL D, HOME](screenshots/model-d-home.png) | ![M400 IVORY, HOME](screenshots/ivory-home.png) |

## Build and licenses

v1.0.1 is distributed as source. Build a local installable package using lawfully obtained recordings and vendor tools. The repository contains the code, artwork and build instructions. Code license and component notices are in [LICENSE](LICENSE), [LICENSING.md](LICENSING.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The project FM-1 with Puya P25Q80 (JEDEC `0x856014`) was physically tested. UC25HQ80 (`0xB36014`) is handled by the firmware and loader but has not been physically validated with v1.0.1.

Based on FMEL-1 by Antonio Altea and contributors. FLUTE, STRINGS and CHOIR recordings are by Bernie Kornowicz (Taijiguy), originally published through Leisureland.

mellodron is an independent project and is not affiliated with or endorsed by M-VAVE, Mellotron or Streetly Electronics.
