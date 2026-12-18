# Changelog

## 1.0.1

- Corrected the Layer Mix cursor in SEL. It now moves toward SECONDARY as MIX increases. Audio gain law, stored parameters and preset data are unchanged.
- Confirmed this correction on the project's FM-1. Offline checks found identical audio across 19,456,000 stereo frames, and the application update and rollback passed in simulation.

## 1.0

- First stable v1.0-series package based on v0.9 FX/EDIT, with versioned startup and its own firmware identity.
- Retains the original GRAIN delay, the eight stable effects, three instrument banks, both themes and the factory and user preset structure.
- The v0.9 base passed the project's physical performance checks. The v1.0 package was validated offline for audio, preset compatibility and rollback.

## v1.0.1 public release package

- Prepared the installable FM-1 `.fwsc` with its corresponding source archive and SHA-256 manifest.
- Updated release, installation and licensing documentation for direct freeware distribution with sample credits.

### Corresponding-source completion

- Added the exact generated sample-bank header to the public source tree and aligned `fmhub.json` with the Hub sound-source field format. The firmware binary and DSP are unchanged.

## v1.0.1 package identity correction

- Reissued the installer with package identity `FM-1_972` because `FM-1_971` conflicts with an existing Firmware Hub listing. The application and loader image are unchanged; only the package identity/check data and resulting SHA-256 differ.
