import csv
import hashlib
import io
from pathlib import Path, PurePosixPath
import sys
import wave
import zipfile

archive, mirror, manifest = map(Path, sys.argv[1:])
digest = lambda data: hashlib.sha256(data).hexdigest()

def decode(data):
    with wave.open(io.BytesIO(data), "rb") as recording:
        info = recording.getparams()
        return info, recording.readframes(info.nframes)

def chunks(data):
    start = 12
    result = []
    while start + 8 <= len(data):
        size = int.from_bytes(data[start + 4:start + 8], "little")
        result.append(data[start:start + 4].decode("ascii", "replace") + ":" + str(size))
        start += 8 + size + size % 2
    return " ".join(result)

output = csv.writer(sys.stdout)
output.writerow(["MIDI", "Espejo", "Leisureland", "SHA256 espejo", "SHA256 Leisureland", "Espejo Hz/bit/canales/frames/s", "Leisureland Hz/bit/canales/frames/s", "Chunks espejo", "Chunks Leisureland", "Archivo idéntico", "PCM y formato idénticos", "SHA256 PCM espejo", "SHA256 PCM Leisureland"])
with zipfile.ZipFile(archive) as originals:
    names = {PurePosixPath(name).name.casefold(): name for name in originals.namelist() if not name.startswith("__MACOSX/")}
    for line in manifest.read_text().splitlines():
        midi, name, expected = line.split()
        candidate = (mirror / name).read_bytes()
        if digest(candidate) != expected:
            raise ValueError(f"El espejo local no coincide con el manifiesto: {name}")
        original_name = names[name.casefold()]
        original = originals.read(original_name)
        a, pcm_a = decode(candidate)
        b, pcm_b = decode(original)
        fmt = lambda x: f"{x.framerate}/{x.sampwidth * 8}/{x.nchannels}/{x.nframes}/{x.nframes / x.framerate:.6f}"
        output.writerow([midi, name, original_name, expected, digest(original), fmt(a), fmt(b), chunks(candidate), chunks(original), candidate == original, a == b and pcm_a == pcm_b, digest(pcm_a), digest(pcm_b)])
