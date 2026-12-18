# Installation and recovery

Download `mellodron-v1.0.1.fwsc` from the [GitHub v1.0.1 release](https://github.com/eduskii/mellodron/releases/tag/v1.0.1). Verify its SHA-256 against `SHA256SUMS.txt` attached to that release before installing. The package is for the M-VAVE FM-1 and leaves the bootloader in place.

| Hardware | Evidence and scope |
| --- | --- |
| FM-1, 1 MiB, Puya P25Q80, JEDEC `0x856014` | Physically tested with m-bootloader 2.4. The v1.0.1 Layer Mix fix was confirmed on this unit. |
| FM-1, 1 MiB, UC25HQ80, JEDEC `0xB36014` | Firmware and loader recognize this ID, but v1.0.1 has not been physically tested on this chip. |
| Other IDs, larger flashes or other board variants | Not validated for this package. SMK-37 and related models require their own build and are outside this release. |

Check the actual chip and board. A product label or purchase date does not identify the flash reliably. m-bootloader 2.4 is the tested baseline, not a claim of support for every bootloader and board combination.

1. Back up the original unit and your user data with a supported **read** operation before updating. Keep the complete dump private and have a known-good package and recovery route.
2. Verify the release package against the published SHA-256. Connect the FM-1 with a reliable USB data cable and adequate power.
3. Use a compatible FM-1 tool that explicitly supports an application-only update while retaining the existing bootloader and device data. In the tested m-bootloader workflow, choose the firmware/application operation and check the expected application window `[0x4000, 0x93000)`. Stop if the tool proposes to replace the bootloader, erase user data or write a full flash dump.
4. Let the write and verification finish. After restart, check the version splash, instrument playback and USER preset loading.

For a compatible running firmware, the included MIDI installer has a read-only `--info` mode. It checks the family and update route before writing. Do not use override options to bypass a rejected device. Stock or unrelated firmware may need a different entry route.

If the application can still run, hold both octave buttons together for at least five seconds to enter USB rescue mode. On the tested m-bootloader setup, REC at power-on enters download mode and PLAY at power-on enters the recovery menu. For rollback, apply a verified previous FM-1 package with the same application-only method. Recovery for an undetected or non-booting unit depends on its bootloader. [FM-1 development wiki, recovery](https://sbegueria.github.io/fm1-dev-wiki/Recovery.html).

See [LICENSE](LICENSE) and [LICENSING.md](LICENSING.md).
