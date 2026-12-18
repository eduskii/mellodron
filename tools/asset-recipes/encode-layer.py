"""Encode the user-approved illustration as indexed sprites for the FM-1."""
from itertools import groupby
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageOps

source = Image.open(sys.argv[1]).convert("RGB")
out = Path(sys.argv[2])
preview = Path(sys.argv[3])
preview.mkdir(exist_ok=True, parents=True)
W, H = 80, 72
art = [(44, 103, 484, 403), (587, 75, 971, 436), (1042, 115, 1517, 433)]
titles = [(164, 27, 362, 95), (644, 25, 890, 101), (1175, 26, 1390, 99)]

def indexed(bounds, bank):
    crop = source.crop(bounds)
    if bank == 1:
        # The Strings title overlaps the crop above the neck; retain the scroll on the right.
        ImageDraw.Draw(crop).rectangle((0,0,887-bounds[0],101-bounds[1]),fill=(242,239,228))
    crop = ImageOps.contain(crop, (W-2,H-2), Image.Resampling.LANCZOS)
    sprite = Image.new("L", (W,H))
    data = []
    for r,g,b in crop.get_flattened_data():
        luma=(r*3+g*6+b)//10
        warm=r-b
        if luma < 118:
            color=1
        elif bank==1 and warm>=70 and r-g>=30:
            color=3 if luma<149 else 2
        elif luma<187 or (bank==1 and r-g>=22 and luma<215):
            color=2
        else:
            color=0
        data.append(color)
    fitted=Image.new("L",crop.size)
    fitted.putdata(data)
    sprite.paste(fitted,((W-crop.width)//2,(H-crop.height)//2))
    return sprite

def rle(sprite):
    data=list(sprite.get_flattened_data())
    encoded=bytearray()
    for offset in range(0,len(data),W):
        for color, run in groupby(data[offset:offset+W]):
            n=len(list(run))
            while n:
                count=min(n,64)
                encoded.append(color<<6 | (count-1))
                n-=count
    return encoded

def array(data):
    return "\n".join("    "+", ".join(f"0x{v:02x}" for v in data[i:i+16])+"," for i in range(0,len(data),16))

lines=["/* Derived from the user-approved FLUTE / STRINGS / CHOIR illustration. */",
       "enum { INSTRUMENT_W = 80, INSTRUMENT_H = 72, INSTRUMENT_LABEL_H = 19 };"]
for i,box in enumerate(art):
    sprite=indexed(box,i)
    data=rle(sprite)
    print(i,len(data))
    lines.extend((f"static const uint8_t INSTRUMENT_ART_{i}[] = {{",array(data),"};"))
    for theme,palette in enumerate(((22,22,22,238,233,218,185,120,70,229,109,58),
                                    (242,239,228,41,41,37,183,130,80,148,76,44))):
        img=sprite.convert("P")
        img.putpalette(palette)
        img.convert("RGB").save(preview/f"instrument-{i}-{theme}.png")
lines.append("static const uint8_t *const INSTRUMENT_ART[] = {INSTRUMENT_ART_0, INSTRUMENT_ART_1, INSTRUMENT_ART_2};")
widths=[]
for i,box in enumerate(titles):
    im=source.crop(box).convert("L")
    im=im.crop(im.point(lambda value: 255 if value < 100 else 0).getbbox())
    width=round(im.width*19/im.height)
    mask=im.resize((width,19),Image.Resampling.LANCZOS).point(lambda p: 255 if p<133 else 0, mode="1")
    widths.append(width)
    lines.extend((f"static const uint8_t INSTRUMENT_LABEL_{i}[] = {{",array(mask.tobytes()),"};"))
lines.append("static const struct { uint8_t width; const uint8_t *data; } INSTRUMENT_LABEL[] = {")
lines.extend(f"    {{{w}, INSTRUMENT_LABEL_{i}}}," for i,w in enumerate(widths))
lines.extend(("};",""))
out.write_text("\n".join(lines))
