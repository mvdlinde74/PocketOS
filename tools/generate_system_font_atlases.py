#!/usr/bin/env python3
"""Rasterize the canonical PocketOS SemiBold source into native 2bpp atlases.

Requires Pillow with FreeType for generation only. Legacy C++ identifiers,
character range, cell sizes, spacing rule, and target memory costs are stable.
"""
import argparse
from hashlib import sha256
from pathlib import Path
from PIL import ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT = ROOT / "design/PocketOS-SemiBold.ttf"
OUTPUT = ROOT / "src/resources/fonts"

def render(size, width, height, baseline, gap, space):
    font = ImageFont.truetype(str(FONT), size, layout_engine=ImageFont.Layout.BASIC)
    atlas_width, atlas_height = 16 * width, 6 * height
    pixels = bytearray(atlas_width * atlas_height // 4)
    advances = [space]
    for index in range(1, 96):
        cp = index + 32
        # DEL is an explicit replacement glyph, like other unsupported bytes.
        char = "?" if cp == 127 else chr(cp)
        mask, offset = font.getmask2(char, anchor="ls")
        samples = [(x, y + offset[1] + baseline, alpha)
                   for y in range(mask.size[1]) for x in range(mask.size[0])
                   if (alpha := (mask[y * mask.size[0] + x] * 3 + 127) // 255)]
        if not samples:
            raise ValueError(f"{size}px: U+{cp:04X} has no ink")
        left = min(x for x, _, _ in samples)
        right = max(x for x, _, _ in samples) - left
        if right >= width or any(not 0 <= y < height for _, y, _ in samples):
            raise ValueError(f"{size}px: U+{cp:04X} would clip")
        advances.append(right + 1 + gap)
        for x, y, alpha in samples:
            position = ((index // 16 * height + y) * atlas_width
                        + index % 16 * width + x - left)
            pixels[position // 4] |= alpha << (6 - 2 * (position % 4))
    name = f"font_freesans_2bpp_{size}px"  # stable legacy resource symbol
    rows = ["// Auto-generated from design/PocketOS-SemiBold.ttf (GNU FreeSans derivative).",
            "// See design/FONT.md for source, license and regeneration.",
            f"// TTF SHA256: {sha256(FONT.read_bytes()).hexdigest()}",
            "#pragma once", "", '#include "pocketos/resource.h"', "",
            f"inline constexpr uint8_t {name}_sizes[96] = {{"]
    rows.extend("    " + ", ".join(map(str, advances[i:i+16])) + ","
                for i in range(0, 96, 16))
    rows += ["};", "", f"inline constexpr uint8_t {name}_pixels[{len(pixels)}] = {{"]
    rows.extend("    " + ", ".join(f"0b{b:08b}" for b in pixels[i:i+16]) + ","
                for i in range(0, len(pixels), 16))
    rows += ["};", "", f"inline constexpr PocketOSSurface {name}_surface {{",
             f"    PocketOSSurfaceFormat::Mask2Bpp, {atlas_width}, {atlas_height},",
             f"    sizeof({name}_pixels), {name}_pixels", "};",
             f"inline constexpr PocketOSFont {name} {{",
             f"    0x20, 0x7f, 16, 6, {width}, {height},",
             f"    {name}_sizes, &{name}_surface", "};",
             f"static_assert(sizeof({name}_pixels) * 8u ==",
             f"              {atlas_width}u * {atlas_height}u * 2u,",
             '              "font atlas size does not match its dimensions");', ""]
    return name, "\n".join(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for profile in [(16, 16, 17, 13, 1, 5), (32, 31, 33, 25, 2, 9)]:
        name, result = render(*profile)
        path = OUTPUT / (name + ".h")
        if args.check:
            if path.read_text() != result:
                raise SystemExit(f"{path}: stale atlas")
        else:
            path.write_text(result)
        print(f"{name}: verified" if args.check else f"{name}: generated")

if __name__ == "__main__":
    main()
