#!/usr/bin/env python3
"""Repack stable ADPCM decoder states without modifying audio or loop positions."""
import re
from pathlib import Path

from prepare_banks import parse, array

ROOT = Path(__file__).resolve().parents[1]
STABLE = ROOT / "mello-dron/firmware/gen/mel_tapes.h"
TARGET = ROOT / "mello-dron-v0.2/firmware/gen/mel_tapes.h"


def main():
    original = STABLE.read_text()
    zones, states, audio = parse(original)
    sparse, loops, compact = [], [], []
    for off, length, loop, ck, *meta in zones:
        assert length % 256 == 0 and loop % 256 == 0
        compact.append([off, length, loop, len(sparse), *meta])
        sparse.extend(states[ck:ck + length // 256:2])
        loops.append(states[ck + loop // 256])
    replacement = (
        "static const mel_zone_t MEL_ZONE[MEL_NZONES] = {\n"
        + array(compact, lambda z: "{" + ", ".join(map(str, z)) + "}", 1)
        + "\n};\nstatic const uint32_t MEL_CKS[] = {\n"
        + array(sparse, lambda v: f"0x{v:08x}", 8)
        + "\n};\nstatic const uint32_t MEL_LOOP_CKS[MEL_NZONES] = {\n"
        + array(loops, lambda v: f"0x{v:08x}", 8) + "\n};\n"
    )
    start = original.index("static const mel_zone_t MEL_ZONE")
    end = original.index("static const uint32_t MEL_POW2", start)
    result = original[:start] + replacement + original[end:]
    new_zones, new_states, new_audio = parse(result)
    assert new_audio == audio and new_states == sparse
    assert all(a[:3] == b[:3] and a[4:] == b[4:] for a, b in zip(zones, new_zones, strict=True))
    assert len(re.findall(r"0x[0-9a-f]{8}", replacement)) == len(sparse) + len(loops)
    TARGET.write_text(result)
    print(f"ADPCM intacto, {len(loops)} estados de loop, ahorro bruto {4 * (len(states) - len(sparse) - len(loops))} B")


if __name__ == "__main__":
    main()
