#!/usr/bin/env python3
"""Build a real intermediate-weight, static TrueType UI font from GNU FreeSans.

Generation only: Python fontTools and libfreetype are required. No runtime
or FAST build dependency. See design/FONT.md for the pinned upstream source.
"""
import argparse
import ctypes as C
import ctypes.util
from hashlib import sha256
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.ttLib.tables._g_l_y_f import GlyphCoordinates

SOURCE_SHA256 = "c80858440d8fb618e0ac5ff6f16251dbfa6b3316f00f3cdd17d477297dd87b04"
STRENGTH = 38  # 1000 UPM; H stem grows 93 -> 131 (upstream Bold is 150).
SCALE = 64
FAMILY = "PocketOS-SemiBold"
VERSION = "1.001"

class Vector(C.Structure):
    _fields_ = [("x", C.c_long), ("y", C.c_long)]

class Outline(C.Structure):
    _fields_ = [("n_contours", C.c_short), ("n_points", C.c_short),
                ("points", C.POINTER(Vector)), ("tags", C.POINTER(C.c_ubyte)),
                ("contours", C.POINTER(C.c_short)), ("flags", C.c_int)]


def embolden(glyph, ft):
    if glyph.numberOfContours <= 0:
        return
    points = (Vector * len(glyph.coordinates))(
        *(Vector(x * SCALE, y * SCALE) for x, y in glyph.coordinates))
    tags = (C.c_ubyte * len(points))(*(int(flag) & 1 for flag in glyph.flags))
    contours = (C.c_short * len(glyph.endPtsOfContours))(*glyph.endPtsOfContours)
    outline = Outline(len(contours), len(points), points, tags, contours, 0)
    error = ft(C.byref(outline), STRENGTH * SCALE, STRENGTH * SCALE)
    if error:
        raise ValueError(f"FreeType outline emboldening error {error}")
    # Centre growth on the existing design, preserving advances and baseline.
    glyph.coordinates = GlyphCoordinates([
        (round(p.x / SCALE - STRENGTH / 2),
         round(p.y / SCALE - STRENGTH / 2)) for p in points])


def generate(source, output):
    if sha256(source.read_bytes()).hexdigest() != SOURCE_SHA256:
        raise ValueError("unexpected FreeSans source; see design/FONT.md")
    library = C.CDLL(ctypes.util.find_library("freetype") or "libfreetype.so.6")
    ft = library.FT_Outline_EmboldenXY
    ft.argtypes = [C.POINTER(Outline), C.c_long, C.c_long]
    ft.restype = C.c_int
    font = TTFont(source, recalcTimestamp=False)
    # UI languages and symbols, including Latin Extended, Greek and Cyrillic.
    # Restrict the derived font to these blocks; do not pretend to qualify every
    # script from the upstream font.
    options = subset.Options()
    options.hinting = False
    options.name_IDs = ["*"]
    options.name_languages = ["*"]
    options.name_legacy = True
    sub = subset.Subsetter(options=options)
    blocks = [(0x20, 0x024F), (0x0300, 0x052F), (0x1E00, 0x1FFF),
              (0x2000, 0x206F), (0x20A0, 0x20CF), (0x2100, 0x27BF)]
    sub.populate(unicodes={cp for lo, hi in blocks for cp in range(lo, hi + 1)})
    sub.subset(font)
    glyf = font["glyf"]
    for name in font.getGlyphOrder():
        try:
            embolden(glyf[name], ft)
        except ValueError as exc:
            raise ValueError(f"{name}: {exc}") from exc
    for name in font.getGlyphOrder():
        glyph = glyf[name]
        glyph.recalcBounds(glyf)
        advance, _ = font["hmtx"][name]
        font["hmtx"][name] = (advance, getattr(glyph, "xMin", 0))
    glyf.removeHinting()
    for tag in ("fpgm", "prep", "cvt ", "FFTM"):
        if tag in font:
            del font[tag]
    os2 = font["OS/2"]
    os2.usWeightClass = 600
    os2.fsSelection &= ~((1 << 5) | (1 << 6))  # neither Bold nor Regular
    font["head"].macStyle &= ~3
    # One static family: CoreText preview and Amadine resolve the same name.
    # Regular is the style within this single-face family, not the outline weight.
    names = {1: FAMILY, 2: "Regular", 3: FAMILY + "-" + VERSION,
             4: FAMILY, 5: "Version " + VERSION, 6: FAMILY,
             16: FAMILY, 17: "Regular", 18: FAMILY}
    table = font["name"]
    table.names = [n for n in table.names if n.nameID not in (*names, 20, 21, 22, 25)]
    for nid, value in names.items():
        table.setName(value, nid, 3, 1, 0x409)
        table.setName(value, nid, 1, 0, 0)
    copyright = table.getDebugName(0)
    table.setName(copyright + " Modified 2026 by PocketOS contributors.", 0, 3, 1, 0x409)
    table.setName("PocketOS contributors; derived from GNU FreeFont", 8, 3, 1, 0x409)
    table.setName("Intermediate weight generated from FreeSans outlines; GPL-3.0-or-later with font embedding exception.", 10, 3, 1, 0x409)
    font["head"].fontRevision = float(VERSION)
    font.save(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    generate(args.source, args.output)
