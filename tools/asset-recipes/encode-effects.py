"""Rasterize and compress the approved FX/EDIT sheet for a four-index LCD palette."""
from collections import defaultdict
from itertools import groupby
from pathlib import Path
import csv
import sys

from PIL import Image, ImageDraw, ImageOps

source=Image.open(sys.argv[1]).convert("RGB")
header=Path(sys.argv[2])
root=Path(sys.argv[3])
labels=("tape","bbd","digital","grain","spring","plate","hall","cloud")
art=[(35,143,368,421),(404,148,744,420),(793,169,1132,414),(1176,156,1512,416),
     (25,634,366,886),(410,617,740,884),(789,626,1129,888),(1169,625,1520,884)]
titles=[(121,62,278,138),(505,65,657,129),(852,64,1070,136),(1251,63,1438,133),
        (90,550,309,623),(490,547,667,615),(888,545,1039,614),(1250,545,1443,616)]
palettes=[[(22,22,22),(238,233,218),(167,123,86),(229,109,58)],
          [(242,239,228),(41,41,37),(179,170,151),(148,59,50)]]
thresholds=[(96,162),(98,155),(100,162),(112,172),(100,158),(100,163),(100,162),(148,176)]

# Encode the original artwork only. Mask three display digits so the engraving
# cannot be mistaken for a live parameter value.
def prepare(i):
    x,y,_,_=art[i]
    crop=source.crop(art[i])
    draw=ImageDraw.Draw(crop)
    def rect(bounds, color):
        a,b,c,d=bounds
        draw.rectangle((a-x,b-y,c-x,d-y),fill=color)
    if i==2:
        rect((832,214,1090,287),(42,33,22))
        for x0 in (908,956,1004):
            rect((x0,246,x0+30,251),(201,74,39))
    elif i==1:
        draw.polygon([(115,93),(254,118),(229,157),(90,124)],fill=(75,57,32))
    elif i==3:
        for x0,y0 in ((1259,224),(1279,308),(1303,219),(1332,305),
                      (1368,217),(1392,304),(1419,227),(1439,294)):
            draw.rectangle((x0-x,y0-y,x0-x+5,y0-y+5),fill=(231,144,52))
    return crop

def raster(i,w,h):
    crop=ImageOps.contain(prepare(i),(w-2,h-2),Image.Resampling.LANCZOS)
    # Treat the mostly light, low-saturation paper as empty, suppressing stipple at native scale.
    low,mid=thresholds[i]
    pixels=[]
    for r,g,b in crop.get_flattened_data():
        l=(3*r+6*g+b)//10
        color=0
        if i in (2,3) and r>150 and r-g>64 and g-b>14:
            color=3
        elif l<low:
            color=1
        elif i==7 and 158<=l<185:
            color=3
        elif l<mid or (i!=7 and r-g>30 and l<202):
            color=2
        pixels.append(color)
    inner=Image.new("L",crop.size); inner.putdata(pixels)
    canvas=Image.new("L",(w,h)); canvas.paste(inner,((w-crop.width)//2,(h-crop.height)//2))
    return canvas

def packed(im):
    px=list(im.get_flattened_data())
    return bytes(sum(px[i+j]<<(6-j*2) for j in range(4)) for i in range(0,len(px),4))

def mono(im):
    w=im.width
    px=[int(c in (1,3) or (c==2 and ((i//w+i%w)&1)==0))
        for i,c in enumerate(im.get_flattened_data())]
    return bytes(sum(px[i+j]<<(7-j) for j in range(8)) for i in range(0,len(px),8))

def rle(im):
    return sum((len(list(g))+63)//64 for _,g in groupby(im.get_flattened_data()))

def compress(data):
    # Literal packets (1..128 bytes) or a backreference (3..130 bytes, 1..256 bytes back).
    out=bytearray(); pending=bytearray(); seen=defaultdict(list)
    def index(i):
        if i+3<=len(data): seen[data[i:i+3]].append(i)
    def flush():
        if pending: out.append(len(pending)-1); out.extend(pending); pending.clear()
    i=0
    while i<len(data):
        length=0; dist=0
        for at in reversed(seen[data[i:i+3]]):
            if i-at>256: break
            n=3
            while n<min(130,len(data)-i) and data[at+n]==data[i+n]: n+=1
            if n>length: length=n; dist=i-at
            if n==130: break
        if length>=4:
            flush(); out.extend((0x80|(length-3),dist-1))
            for j in range(i,i+length): index(j)
            i+=length
        else:
            pending.append(data[i]); index(i); i+=1
            if len(pending)==128: flush()
    flush()
    return bytes(out)

def name_mask(i, height):
    im=source.crop(titles[i]).convert("L")
    im=im.crop(im.point(lambda v:255 if v<100 else 0).getbbox())
    w=round(im.width*height/im.height)
    mask=im.resize((w,height),Image.Resampling.LANCZOS).point(lambda v:255 if v<138 else 0,mode="1")
    return w,mask.tobytes()

def arr(data):
    return "\n".join("    "+", ".join(f"0x{b:02x}" for b in data[i:i+16])+"," for i in range(0,len(data),16))

root.mkdir(exist_ok=True,parents=True)
sizes=[(64,64),(80,64),(96,64)]
rows=[]
for w,h in sizes:
    for i,label in enumerate(labels):
        im=raster(i,w,h); data=packed(im)
        rows.append([label,w,h,w*h//8,len(data),rle(im),len(compress(data)),len(compress(mono(im)))])
        for t,palette in enumerate(palettes):
            rgb=Image.new("RGB",im.size)
            rgb.putdata([palette[c] for c in im.get_flattened_data()])
            rgb.save(root/f"{label}-{w}x{h}-{t}.png")
with (root.parent/"tamano.csv").open("w",newline="") as f:
    writer=csv.writer(f);writer.writerow(["efecto","ancho","alto","1bit","2bits","rle","lz","lz-1bit"]);writer.writerows(rows)
# The branches make it possible to compare two independent builds.
compact=[(64,64),(64,64),(80,64),(64,64),(64,64),(64,64),(64,64),(64,64)]
wide=[(80,64),(80,64),(96,64),(96,64),(96,64),(96,64),(96,64),(96,64)]
lines=["/* Indexed artwork derived from the user's approved FX/EDIT sheet. */"]
economy=set(range(8))-{0,2,3}
variants=(("#if defined(FX_ART_WIDE)",wide,set(),20),
          ("#elif defined(FX_ART_MONO)",compact,economy,20),
          ("#elif defined(FX_ART_RESERVE)",[(64,64)]*8,set(range(8))-{2},14),
          ("#else",compact,set(),20))
for condition, selection, mono_ids, title_height in variants:
    lines.extend((condition,f"#define FX_TITLE_H {title_height}u"))
    for i in range(8):
        w,data=name_mask(i,title_height)
        lines.extend((f"static const uint8_t FX_NAME_{i}[] = {{",arr(compress(data)),"};"))
    for i,(w,h) in enumerate(selection):
        im=raster(i,w,h)
        data=compress(mono(im) if i in mono_ids else packed(im))
        lines.extend((f"static const uint8_t FX_ART_{i}[] = {{",arr(data),"};"))
    lines.append("static const struct { uint8_t width, title_width, depth; const uint8_t *art, *title; } FX_ART[] = {")
    lines.extend(f"    {{{w}, {name_mask(i,title_height)[0]}, {1 if i in mono_ids else 2}, FX_ART_{i}, FX_NAME_{i}}}," for i,(w,h) in enumerate(selection))
    lines.append("};")
lines.extend(("#endif",""))
header.write_text("\n".join(lines))
