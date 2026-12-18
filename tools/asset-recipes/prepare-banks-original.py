#!/usr/bin/env python3
"""Build the private sample header from FMEL-1 v1.3 and local MkII Violins WAVs."""
import argparse
import importlib.util
import re
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
UPSTREAM = ROOT / "references/fmel-1"
TARGET = ROOT / "mello-dron/firmware/gen/mel_tapes.h"
RATE = 11025
ROOTS = (44, 47, 50, 53, 56, 59, 62, 65, 68, 71, 74, 77)


def upstream_codec():
    spec = importlib.util.spec_from_file_location("fmel_codec", UPSTREAM / "tools/gen_tapes.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def parse(header):
    def body(name):
        return re.search(r"\b" + name + r"\b[^=]*=\s*\{(.*?)\};", header, re.S)[1]

    zones = [list(map(int, re.findall(r"-?\d+", row))) for row in re.findall(r"\{([^}]+)\}", body("MEL_ZONE"))]
    checkpoints = [int(v, 16) for v in re.findall(r"0x[0-9a-fA-F]+", body("MEL_CKS"))]
    data = bytes(map(int, re.findall(r"\d+", body("MEL_DATA"))))
    return zones, checkpoints, data


def extract(zones, checkpoints, data, start, end, offsets):
    first = zones[start]
    last = zones[end]
    offset, ck = offsets
    relocated = [[z[0] - first[0] + offset, *z[1:3], z[3] - first[3] + ck, *z[4:]] for z in zones[start:end]]
    return relocated, checkpoints[first[3]:last[3]], data[first[0]:last[0]]


def strings(wav_dir, seconds, offsets):
    codec = upstream_codec()
    files = {codec.midi_of(path.stem): path for path in wav_dir.glob("*.wav")}
    offset, ck = offsets
    sample_count = int(seconds * RATE) // codec.CK * codec.CK
    waves = []
    for root in ROOTS:
        pcm = codec.resample(codec.read_wav(files[root]), RATE)
        if len(pcm) < sample_count:
            raise ValueError(f"{files[root]} es más corto que el objetivo")
        waves.append(pcm[:sample_count])
    gain = min(1.0, 0.96 / max(np.max(np.abs(x)) for x in waves))
    zones, checkpoints, data = [], [], bytearray()
    for index, (root, pcm) in enumerate(zip(ROOTS, waves)):
        # Per-bank gain preserves the natural relative levels between keys.
        looped, loop_start = codec.loop(pcm * gain, RATE)
        samples = np.clip(np.rint(looped * 32768), -32768, 32767).astype(np.int16)
        encoded, states = codec.blk_encode(samples)
        lo = root - 1 if index else 0
        hi = root + 1 if index < len(ROOTS) - 1 else 127
        zones.append([offset + len(data), len(samples), loop_start, ck + len(checkpoints),
                      root, lo, hi, 1, 0, 32, 0, 0, 32767, 0, 0])
        checkpoints.extend((a & 0xffff) | ((b & 0xffff) << 16) for a, b in states)
        data.extend(encoded)
        print(f"{files[root].name}: {len(samples)} muestras, loop desde {loop_start}")
    return zones, checkpoints, data


def array(values, format_value, columns):
    return "\n".join("    " + ", ".join(map(format_value, values[i:i + columns])) + ","
                     for i in range(0, len(values), columns))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wav_dir", type=Path)
    parser.add_argument("--seconds", type=float, default=3.93)
    args = parser.parse_args()
    if not 1.5 <= args.seconds <= 4.0:
        parser.error("Usa una duración entre 1,5 y 4 segundos")
    header = (UPSTREAM / "firmware/gen/mel_tapes.h").read_text()
    original = parse(header)
    flute = extract(*original, 0, 12, (0, 0))
    violins = strings(args.wav_dir, args.seconds, (len(flute[2]), len(flute[1])))
    choir = extract(*original, 12, 24, (len(flute[2]) + len(violins[2]), len(flute[1]) + len(violins[1])))
    zones = flute[0] + violins[0] + choir[0]
    checkpoints = flute[1] + violins[1] + choir[1]
    data = flute[2] + violins[2] + choir[2]
    tables = header[header.index("static const uint32_t MEL_POW2"):header.index("static const uint8_t MEL_DATA")]
    preface = header[header.index("#define MEL_RATE"):header.index("#define MEL_NSETS")]
    piano_constants = header[header.index("#define MEL_PNO_BITS"):header.index("static const mel_zone_t MEL_ZONE")]
    content = f"""/* Private generated banks. See docs/referencias-y-licencias.md. */
{preface}#define MEL_NSETS 3u
#define MEL_NZONES {len(zones)}u
static const char *const MEL_SET_NAME[MEL_NSETS] = {{"FLUTE", "STRINGS", "CHOIR"}};
static const uint8_t MEL_SET_Z0[MEL_NSETS] = {{0, 12, 24}};
static const uint8_t MEL_SET_NZ[MEL_NSETS] = {{12, 12, 12}};
static const uint8_t MEL_SET_STRUCK[MEL_NSETS] = {{0, 0, 0}};
static const uint8_t MEL_SET_UPCUT[MEL_NSETS] = {{0, 0, 0}};
static const int8_t MEL_SET_PLAY[MEL_NSETS][4] = {{{{72, 0, 4, 18}}, {{72, 0, 4, 18}}, {{72, 0, 4, 18}}}};
{piano_constants}static const mel_zone_t MEL_ZONE[MEL_NZONES] = {{
{array(zones, lambda z: "{" + ", ".join(map(str, z)) + "}", 1)}
}};
static const uint32_t MEL_CKS[] = {{
{array(checkpoints, lambda v: f"0x{v:08x}", 8)}
}};
{tables}static const uint8_t MEL_DATA[] = {{
{array(data, str, 24)}
}};
"""
    TARGET.write_text(content)
    print(f"{TARGET.name}: {len(data)} B de audio, {4 * len(checkpoints)} B de estados")


if __name__ == "__main__":
    main()
