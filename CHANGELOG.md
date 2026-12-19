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

- Rebuilt the release with project-specific identity `FM-1_971000101`, consistently embedded in the application and package. This replaces the earlier identity, which overlapped another Firmware Hub project's reserved range. Audio, DSP and user-facing behavior are unchanged. Retest this exact package on hardware before publication.

## v1.0.1 documentation refresh

- Clarifies that the installable `.fwsc` is downloadable from the release; compiling from source is optional. Updated the PDF manual and release description to match.
