"""Build simulator-only alternatives and compute exact bank bytes."""
from functools import lru_cache
import csv
import json
from pathlib import Path
import re
import runpy
import sys

import numpy as np

source, out = map(Path, sys.argv[1:3])
out.mkdir(parents=True, exist_ok=True)
root = Path(__file__).resolve().parents[3]
script = runpy.run_path(str(root / "scripts/prepare_banks.py"))
codec = script["upstream_codec"]()
header = (root / "mello-dron-v0.8/firmware/gen/mel_tapes.h").read_text()
zones, checkpoints, encoded = script["parse"](header)
original = tuple(z[4] for z in zones[:12])
rate = 11025
files = {codec.midi_of(f.stem): f for f in source.glob("*.wav")}
assert sorted(files) == list(range(43,78)), "Expected all 35 notes G2–F5"

def choose_roots(k):
    pitches = sorted(files)
    for max_shift in range(1, 8):
        @lru_cache(None)
        def select(lo, left):
            if not left:
                return (0, 0, ()) if lo == 78 else None
            best = None
            for hi in range(lo, min(77, lo+2*max_shift)+1):
                rest = select(hi+1, left-1)
                if rest is None:
                    continue
                for p in pitches:
                    if not lo <= p <= hi or max(p-lo,hi-p) > max_shift:
                        continue
                    candidate = (rest[0]+sum((p-n)**2 for n in range(lo,hi+1)),
                                 rest[1]+(p not in original),(p,)+rest[2])
                    best = candidate if best is None or candidate < best else best
            return best
        result = select(43,k)
        if result is not None:
            return result[2]

bank_plans = [("A",original,18944),("B",choose_roots(8),28160),("C",choose_roots(6),38144),
              ("D",choose_roots(6),43008),("E",choose_roots(5),44032),("F",choose_roots(4),55040)]
loop_states = [int(v,16) for v in re.findall(r"0x[0-9a-fA-F]+",
    header.split("MEL_LOOP_CKS[MEL_NZONES]")[1].split("};",1)[0])]
other_zones = zones[12:]
tx = script["array"]
def packed(state):
    return (state[0]&0xffff) | (state[1]<<16)

def replace_symbol(text,name,content):
    pattern = r"(\b"+name+r"\b[^=]*=\s*\{).*?(\};)"
    return re.sub(pattern,lambda m:m[1]+"\n"+content+"\n"+m[2],text,count=1,flags=re.S)

raw = {note:codec.resample(codec.read_wav(f),rate) for note,f in files.items()}
gain = min(1.0,.90/max(np.max(abs(w[:56000])) for w in raw.values()))
rows=[]
all_plans=[]
for label,roots,n in bank_plans:
    data=bytearray()
    cks=[]
    states=[]
    desc=[]
    sizes=[]
    bounds=[(a+b)//2 for a,b in zip(roots,roots[1:])]
    for index,note in enumerate(roots):
        x=raw[note][:n].copy()*gain
        width=int(rate*.075)
        a=x[-width:].copy()
        ne=np.linalg.norm(a)+1e-12
        candidates=range(5632,min(11264,n//2),256)
        def similarity(at):
            b=x[at-width:at]
            return np.dot(a,b)/(ne*(np.linalg.norm(b)+1e-12))
        start=max(candidates,key=similarity)
        corr=similarity(start)
        w=np.linspace(0,np.pi/2,width)
        x[-width:]=(a*np.cos(w)+x[start-width:start]*np.sin(w))/np.sqrt(
            1+2*max(0,corr)*np.cos(w)*np.sin(w))
        samples=np.clip(np.rint(x*32768),-32768,32767).astype(np.int16)
        payload, full=codec.ima_encode(samples)
        lo=0 if index==0 else bounds[index-1]+1
        hi=127 if index==len(roots)-1 else bounds[index]
        desc.append([len(data),n,start,len(cks),note,lo,hi,1,3,32,0,0,32767,0,0])
        data.extend(payload)
        cks.extend(map(packed,full[::2]))
        states.append(packed(full[start//256]))
        sizes.append((n-start)/rate)
        rows.append([label,note,lo,hi,n,start,n-start,n/rate,(n-start)/rate,float(corr)])
    size=len(data)+len(cks)*4+len(roots)*36
    plan=dict(option=label,roots=roots,samples=n,duration=n/rate,loop_min=min(sizes),loop_max=max(sizes),
              max_shift=max(min(abs(p-r) for r in roots) for p in range(43,78)),
              bytes=size,remaining=11652+115872-size)
    all_plans.append(plan)
    delta_data=len(data)-zones[12][0]
    delta_cks=len(cks)-zones[12][3]
    desc.extend([[z[0]+delta_data,z[1],z[2],z[3]+delta_cks,*z[4:]] for z in other_zones])
    data.extend(encoded[zones[12][0]:])
    cks.extend(checkpoints[zones[12][3]:])
    states.extend(loop_states[12:])
    modified=header.replace("#define MEL_NZONES 36u",f"#define MEL_NZONES {len(desc)}u")
    for name,content in [
        ("MEL_SET_Z0",f"0, {len(roots)}, {len(roots)+12}"),
        ("MEL_SET_NZ",f"{len(roots)}, 12, 12"),
        ("MEL_ZONE",tx(desc,lambda z:"{"+", ".join(map(str,z))+"}",1)),
        ("MEL_CKS",tx(cks,lambda x:f"0x{x:08x}",8)),
        ("MEL_LOOP_CKS",tx(states,lambda x:f"0x{x:08x}",8)),
        ("MEL_DATA",tx(data,str,24)),
    ]:
        modified=replace_symbol(modified,name,content)
    dest=out/label
    dest.mkdir(exist_ok=True)
    (dest/"mel_tapes.h").write_text(modified)

(out/"planes.json").write_text(json.dumps(all_plans,indent=2))
with (out/"loops.csv").open("w",newline="") as f:
    w=csv.writer(f)
    w.writerow(["opción","raíz MIDI","límite inferior","límite superior","muestras","inicio loop",
                "muestras de loop","total s","loop s","correlación del empalme"])
    w.writerows(rows)
