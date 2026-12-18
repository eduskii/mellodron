# Installation and recovery

The public v1.0.1 release currently contains no downloadable `.fwsc`. First generate and verify the package using [BUILDING.md](BUILDING.md), then follow the steps below. The GitHub source ZIP is not an installable firmware package. For the v1.0 series, prefer **v1.0.1 (FM-1_971)**. v1.0 uses FM-1_970. The package is for the M-VAVE FM-1.

| Hardware | Evidence and scope |
| --- | --- |
| FM-1, 1 MiB, Puya P25Q80, JEDEC `0x856014` | Project unit tested with m-bootloader 2.4. The v1.0.1 Layer Mix fix was confirmed on this unit. |
| FM-1, 1 MiB, UC25HQ80, JEDEC `0xB36014` | Both firmware storage and the update loader accept this ID in `firmware/hal/fm1_flash_map.h`. No physical test of the mellodron package on this hardware is recorded. The chip check alone does not establish board or bootloader compatibility. |
| Other IDs, larger flashes or other board variants | Unqualified for this package. SMK-37 and related models require their own build and are outside this release. |

Check the actual chip and board. A product label or purchase date does not identify the flash reliably. m-bootloader 2.4 is the tested baseline, not a claim of support for every bootloader and board combination.

1. Back up the original unit and your user data with a supported **read** operation before updating. Keep the complete dump private. Have a known-good package and an established recovery route.
2. Verify the release package against the reference SHA-256 in [BUILDING.md](BUILDING.md). Connect the FM-1 with a reliable USB data cable and make sure it has adequate power.
3. Use a compatible FM-1 tool that explicitly supports an application-only update while retaining the existing bootloader and device data. In the tested m-bootloader workflow, use the firmware/application operation and check the expected application window `[0x4000, 0x93000)`. Stop if the tool proposes to replace the bootloader, erase user data or write a full flash dump.
4. Let the write and verification finish. After restart, check that the splash displays the expected version, that the instrument plays and that existing USER slots can still load.

For a compatible running firmware, the included MIDI installer has a read-only `--info` mode. It checks the family and update route before writing. Avoid override options as a workaround for a rejected device. Stock or unrelated firmware may need a different entry route.

If the application can still run, hold both octave buttons together for at least five seconds to enter its USB rescue mode. On the tested m-bootloader setup, REC at power-on enters download mode and PLAY at power-on enters the recovery menu. For a rollback, apply the verified previous FM-1 package with the same application-only method. Rollback to the preceding mellodron version was verified offline. Recovery instructions for an undetected or non-booting unit depend on the bootloader in the instrument. [FM-1 development wiki, recovery](https://sbegueria.github.io/fm1-dev-wiki/Recovery.html).

This software is provided without warranty. See [LICENSE](LICENSE).
