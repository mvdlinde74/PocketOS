"""Small standard-library TrueType advance reader for generated resource captions.

Resource captions are plain UI labels. Use nominal advances (no shaping) so
the FAST checks need neither a system font nor a Python graphics dependency.
For authored app sheets use normalize_app_design_typography.py with RAQM.
"""
from functools import lru_cache
from pathlib import Path
import struct

FONT = Path(__file__).resolve().parents[1] / "design/PocketOS-SemiBold.ttf"
FAMILY = "PocketOS-SemiBold"

@lru_cache(maxsize=1)
def advances():
    blob = FONT.read_bytes()
    def u16(data, offset):
        return struct.unpack_from(">H", data, offset)[0]
    tables = {}
    for i in range(u16(blob, 4)):
        name, _, offset, size = struct.unpack_from(">4sIII", blob, 12 + i * 16)
        tables[name] = blob[offset:offset+size]
    cmap = tables[b"cmap"]
    for i in range(u16(cmap, 2)):
        _, _, pos = struct.unpack_from(">HHI", cmap, 4 + 8*i)
        if u16(cmap, pos) != 4:
            continue
        sub = cmap[pos:pos+u16(cmap, pos+2)]
        count = u16(sub, 6) // 2
        end, start, delta, ranges = 14, 16+2*count, 16+4*count, 16+6*count
        characters = {}
        hmtx = tables[b"hmtx"]
        last = u16(tables[b"hhea"], 34) - 1
        for j in range(count):
            lo, hi = u16(sub, start+2*j), u16(sub, end+2*j)
            d, r = u16(sub, delta+2*j), u16(sub, ranges+2*j)
            for cp in range(lo, hi+1):
                glyph = u16(sub, ranges+2*j+r+2*(cp-lo)) if r else cp
                if glyph and (glyph+d) & 0xFFFF:
                    index = (glyph+d) & 0xFFFF
                    characters[chr(cp)] = u16(hmtx, 4*min(index,last))
        return characters, u16(tables[b"head"],18)
    raise ValueError("canonical font has no BMP cmap")

def text_advance(value, size):
    chars, units = advances()
    return sum(chars[ch] for ch in value)*size/units
