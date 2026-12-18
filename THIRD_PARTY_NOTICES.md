# Third-party notices

The copyright and SPDX notices in the source files are authoritative. The retained upstream notice appears unchanged in [licenses/UPSTREAM-NOTICES.md](licenses/UPSTREAM-NOTICES.md).

| Component in the stable tree | Attribution and terms |
| --- | --- |
| MEL playback, controls and sequencer | Antonio Altea and contributors, [FMEL-1](https://github.com/AntonioAltea/fmel-1), base v1.3 at `cb21b680568a1239c0705c5e6b33730241c50d97`. GPL-3.0-only. |
| Dinghy platform integration and host support | zvenson, [Dinghy](https://github.com/zvenson/dinghy), with incorporated OberVave platform and loader work. GPL-covered retained code. |
| HAL, USB, storage, loader and tooling | Copyright © 2026 Leo Kuroshita (kurogedelic), Hügelton Instruments, [Felucca](https://github.com/hugelton/Felucca), with [SLOOP](https://github.com/isod89/sloop-fm1) changes by isod89. Retained board-conditional code includes M. Geisler (genkigenki/makkuro). Loader artwork/code notices credit zvenson and Skiff by illuminus5. TRS MIDI ring lineage includes ChanceTheMaker's Salt work. See file headers and the preserved notice. |
| Grain delay, Spring and Cloud design lineage | [JIANT](https://github.com/juanjiant-bit/JIANT), Juan Ignacio Antonucci, Leo Kuroshita and contributors, revision `0e0d2512a757a544805d8d69cbd0a651bf004d12`, GPL-3.0-only. The stable Grain delay adapts the triangular grain windows and grain-latched spray/pitch. |
| Tape delay, Plate and Hall lineage | FMEL-1's moving tap and feedback, and its Plate/Hall implementations with Dattorro, [FoMni](https://github.com/charlesvestal/fm1-fomni) (Charles Vestal) and Felucca antecedents, as credited upstream. See `mel_delay.c`, `mel_reverb.c` and the inherited notices. |
| Block ADPCM predictor data / format | [Erik37](https://github.com/genkigenki/erik37), copyright © 2026 M. Geisler, MPL-2.0, credited for the predictor table and format in `mel.c` and upstream notices. [MPL-2.0 terms](https://www.mozilla.org/en-US/MPL/2.0/). |
| Terminus raster fonts | Copyright © 2020 Dimitar Toshkov Zhekov. SIL OFL 1.1. [Original notice](assets/fonts/Terminus-LICENSE.txt). |
| Libre Baskerville wordmark | Copyright 2012 The Libre Baskerville Project Authors, SIL OFL 1.1. The welcome wordmark is a rasterized design using this face. [Original notice](LibreBaskerville-OFL.txt). |
| SEL and FX/EDIT illustrations and title crops | `mel_instruments.h` and `mel_effect_art.h` derive from project-provided reference sheets. No independent font is distributed for the lettering in those image crops. Both sheets were generated in OpenAI ChatGPT for mellodron. The project owner authorizes their use, modification and redistribution. The derivative headers are intended for GPL-3.0-only to the extent applicable rights permit. The upstream Javi drawings/designburg logo are historical notices and are absent in this candidate. |
| JieLi AC79 SDK and PI32v2 toolchain | The bytes of all three unmodified inputs match the tagged vendor originals. The tag carries Apache-2.0; no root or adjacent NOTICE was found. Include the vendor license and applicable attributions. Keep the separately licensed compiler as a vendor download. [Vendor SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) · [Apache-2.0](https://www.apache.org/licenses/LICENSE-2.0). |
| Tape recordings | **Bernie Kornowicz (Taijiguy), Leisureland**. Original recordings for **FLUTE (MkII Flute), STRINGS (MkII Violins) and CHOIR (8 Choir)**. Kornowicz publicly permits freeware use with source attribution and excludes commercial, for-profit software. mellodron is free of charge and non-monetized, credits him and Leisureland, and relies on those published freeware terms. The recordings remain under their original terms, separate from GPL-3.0-only. [2008 statement](https://www.kvraudio.com/forum/viewtopic.php?start=15&t=236629) · [2021 statement](https://www.kvraudio.com/forum/viewtopic.php?p=8343564) · [Verified provenance](LICENSING.md#recorded-sound-banks). |

M-VAVE, FM-1, Mellotron, Felucca and other product names belong to their respective owners.

### Visual asset audit

| Stable resource | Source and distribution action |
| --- | --- |
| Instrument engravings and cropped names, `mel_instruments.h` | Derived from the SEL reference sheet provided to the project. The editable source sheet and the encoder are included. The project owner confirms ChatGPT generation specifically for mellodron and authorizes redistribution and modification. |
| Four delay and four reverb engravings, `mel_effect_art.h` | Derived from the FX/EDIT reference sheet. The same confirmed project authorization covers this sheet and its derived resources. |
| Older instrument/cassette sprites and Dinghy signet | FMEL-1 credits Javi for sprites and designburg for the signet. The stable tree contains neither the upstream sprite header nor the designburg logo assets. Preserve credits in the upstream notices. If later reused, obtain explicit permission. |
| Reel transport, welcome plate, indicators and panels | Rendered in C with inherited primitives and project-specific layouts. Track provenance through `mel_ui.c`, `gfx.c` and `lcd.c`. Retain source and upstream GPL notices. |
| Recovery screen and bitmap letters | `firmware/loader/ldr_screen.c` carries the inherited recovery display. Retain the OberVave/Skiff credits and GPL notices. |
| Terminus and Libre Baskerville | Build uses the retained monospace raster headers and a 146 × 26 Libre Baskerville wordmark mask. Keep SIL OFL notices and document the exact editable font inputs and final raster procedure. Individual asset headers and font notice files carry the relevant lineage. |
| Native screenshots | Rendered from the stable firmware in two themes. These captures show the same project artwork and separately licensed inherited visual components. |

The generated sample-bank source header `firmware/gen/mel_tapes.h` is included to provide the corresponding source for the installable firmware. The eight FLUTE files obtained from the Strudel mirror match the archived Leisureland WAVs byte for byte. See the [comparison](licenses/FLUTE-COMPARISON.csv) and [LICENSING.md](LICENSING.md#recorded-sound-banks).

Project-artwork provenance and intended terms are recorded in [LICENSING.md](LICENSING.md#project-artwork). The three verified SDK binaries retain JieLi's copyright and separate [Apache-2.0 terms](licenses/JIELI-APACHE-2.0.txt).

The PDF manual embeds DejaVu Sans subsets. [DejaVu font terms](licenses/DEJAVU-FONTS.txt).
