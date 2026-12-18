# Asset production notes

The stable build consumes the checked-in display headers. These recipe sources document how upstream inputs were prepared. The source release includes the approved artwork in [assets/artwork](../../assets/artwork). Obtain the sample waveforms separately and generate the sample bank locally.

- `encode-layer.py` reads the 1536 × 1024 SEL sheet and emits `mel_instruments.h` plus optional previews. `encode-effects.py` reads the corresponding FX/EDIT sheet. The stable source keeps the `FX_ART_RESERVE` section of its generated output (without the surrounding conditional). Both use Python and Pillow. Positional arguments are input PNG, output header and preview directory.
- The historical `prepare-banks-original.py` builds the original bank from local MkII Violins and FMEL-1 data. `prepare-flute-b-original.py` shows how the eight-root v0.8.1 FLUTE variant was assembled onto the pre-existing bank. These scripts are retained for the transformation audit and reference the original project structure. They are not standalone reproducers of the release bank. Their dependencies include NumPy, FMEL-1's tape codec and the pinned pre-v0.8.1 bank. See the top-level license audit for provenance. The build consumes the final exact bank header.
- `mel_logo.h` is the later compact wordmark derived from a Libre Baskerville Italic raster. An exact, editable [one-bit image](../../assets/artwork/wordmark.pbm) preserves the stable mask. The checked-in C array remains the source used for the build.

## Rebuild the release bank from local inputs

Use Python with NumPy (tested with Python 3.13.0 and NumPy 2.5.5). Acquire the sources lawfully and keep them local. The wrapper verifies both the FMEL-1 commit and the expected generated SHA-256.

```sh
python tools/asset-recipes/rebuild-private-bank.py \
  --fmel /path/to/local-fmel-1-v1.3 \
  --violins /path/to/MkII_Violins \
  --flute /path/to/MkII_Flute \
  --output firmware/gen/mel_tapes.h
```

The FMEL-1 checkout must include its original bank, which supplies CHOIR for the recipe. The original CHOIR WAV archive was independently verified against the stable encoded data, loop metadata and decoder states. No audio is downloaded by this wrapper. The WAV directories must contain the original names. The FLUTE input directory must contain all 35 MkII Flute takes because the historical script derives its root layout from the complete set. After generating the header, follow [BUILDING.md](../../BUILDING.md).
