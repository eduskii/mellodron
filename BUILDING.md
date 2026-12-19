# Build mellodron v1.0.1 for FM-1

The v1.0.1 source tree and corresponding-source archive build the same application and update package as the tested reference. They include the exact generated sample-bank header used by that firmware. To regenerate that header from the original recordings instead, follow the local sample preparation steps below. Vendor tools and SDK binaries are obtained locally. Building does not connect to or update the device.

## Requirements

- Linux x86-64, or a host with Docker running a Linux amd64 container. The reference build used Docker Desktop on Apple Silicon and `debian:bookworm-slim`.
- Python 3.13 with Pillow 13.0.0 and NumPy 2.5.5, as used for verification.
- JieLi PI32v2 Clang 4.0.1 from toolchain bundle `20260730.1`. Use `tools/get_toolchain.sh` or obtain that bundle from the vendor.
- JieLi AC79 SDK tag `AC79NN_SDK_V1.2.1_2023-12-13`. The build requires only `uboot.boot`, `cfg_tool.bin` and `cfg/eq_cfg_hw.bin` under `cpu/wl82/tools/`. The build checks each file by SHA-256. [JieLi SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK).

## Local recordings and bank generation

The tracked `firmware/gen/mel_tapes.h` contains the generated bank used in the released firmware, with Bernie Kornowicz (Taijiguy) / Leisureland attribution and its original freeware terms. To regenerate it, obtain the WAV recordings separately and use them under their original terms. The original WAV archives are not included in the repository or release source archive. [Recording terms](LICENSING.md#recorded-sound-banks).

- [MkII Flute WAV archive](https://web.archive.org/web/20240717141129/http://www.leisureland.us/audio/MellotronSamples/MkII%20Flute.zip)
- [MkII Violins WAV archive](https://web.archive.org/web/20230210165402/http://www.leisureland.us/audio/MellotronSamples/MkII%20Violins.zip)
- [8 Choir WAV archive](https://web.archive.org/web/20230210165719/http://www.leisureland.us/audio/MellotronSamples/8%20Choir.zip)
- [FMEL-1 source, pinned to v1.3](https://github.com/AntonioAltea/fmel-1/tree/cb21b680568a1239c0705c5e6b33730241c50d97)

The tested generator uses the 35 named FLUTE WAVs, the named STRINGS WAVs, and the original FMEL-1 v1.3 bank for CHOIR. The original 8 Choir WAV archive is listed for provenance and was independently matched against that bank. Extract each WAV set into a separate folder with WAVs directly inside it. Verify the FLUTE and STRINGS archive hashes below before extracting.

| Local input | SHA-256 |
| --- | --- |
| MkII Flute ZIP | `71a4313d0e4db079afa562e91b582b516c7af7ec0db948ad64cb18bbe5844cd2` |
| MkII Violins ZIP | `280604ea76209046defd6d0d22cf7290506f957c8d42e5984721c01524dc2c5d` |
| 8 Choir ZIP, provenance | `da4c237bcb2103e0a7a380c1791062443d065283d8c190882d2c93829cf47d93` |

From the mellodron source directory, adjust the values to point to your local inputs:

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install Pillow==13.0.0 numpy==2.5.5

mkdir -p local-inputs
git clone https://github.com/AntonioAltea/fmel-1.git local-inputs/fmel-1
git -C local-inputs/fmel-1 checkout --detach cb21b680568a1239c0705c5e6b33730241c50d97
python tools/asset-recipes/rebuild-private-bank.py \
  --fmel local-inputs/fmel-1 \
  --violins local-inputs/violins \
  --flute local-inputs/flute \
  --output firmware/gen/mel_tapes.h
```

The generator checks the FMEL-1 revision and refuses to write a bank whose SHA-256 differs from the v1.0.1 reference. See [build input hashes](licenses/BUILD-INPUT-HASHES.txt).

## Firmware package

```sh
export JIELI_TOOLCHAIN="$PWD/local-inputs/jieli-toolchain"
export AC79_SDK="$PWD/local-inputs/ac79-sdk"
export PYTHON="$PWD/.venv/bin/python"
sh build.sh --release 1.0.1 --board fm1
shasum -a 256 build/mellodron-v1.0.1.fwsc
```

The output is `build/mellodron-v1.0.1.fwsc`, 612,230 bytes, identity `FM-1_971000101`. Verify it against `f10aebc1c9a72f95b320b6b02ee83e0216cc27f038c553f316bd9cf5b6b6da8b`. This is the reference hash for the v1.0.1 package with project-specific identity `FM-1_971000101`, compiled into both the application USB response and package header. The package was rebuilt with this identity and was physically tested on an FM-1 with Puya flash `0x856014`; its sound and DSP are unchanged. A mismatch calls for checking the inputs before attempting installation. [Installation and hardware](INSTALLATION.md).

The firmware source matches v1.0.1, revision `0b32e696d543861a5e9df4863fef98bde4775937`. The distribution tree uses a fresh Git history and credits the inherited code in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
