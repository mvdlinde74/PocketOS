"""Vector artwork for the existing PocketOS image resources.

Native geometry is copied without redrawing. Raster-only RGB565/RLE assets are
represented by filled, integer-grid rectangle subpaths, with no embedded image.
These are editable vector representations of existing pixels, not smooth
reconstructions of an unavailable original outline.
"""

from collections import defaultdict
from html import escape
from pathlib import Path
import re
import xml.etree.ElementTree as ET


def _scalar(source: str, name: str) -> int:
    match = re.search(rf"\b{re.escape(name)}\s*=\s*(\d+)\s*;", source)
    if not match:
        raise ValueError(f"Missing scalar {name}")
    return int(match[1])


def _uint_array(source: str, name: str) -> list[int]:
    match = re.search(rf"\b{re.escape(name)}\[(\d+)\]\s*=\s*\{{([^}}]*)\}}", source)
    if not match:
        raise ValueError(f"Missing array {name}")
    size, body = int(match[1]), match[2]
    items = [field.strip() for field in body.split(",") if field.strip()]
    if len(items) != size or any(not re.fullmatch(r"(?:0x[\dA-Fa-f]+|\d+)", item)
                                 for item in items):
        raise ValueError(f"Malformed array {name}")
    values = [int(item, 16 if item.startswith("0x") else 10) for item in items]
    if any(value > 0xffff for value in values):
        raise ValueError(f"Array {name} has a value outside uint16_t")
    return values


def rgb565_hex(color: int) -> str:
    """Match the RGB565 -> RGB888 expansion used by the resource generator."""
    if not 0 <= color <= 0xffff:
        raise ValueError("RGB565 color out of range")
    return "#{:02x}{:02x}{:02x}".format(
        (color >> 11) * 255 // 31,
        ((color >> 5) & 63) * 255 // 63,
        (color & 31) * 255 // 31,
    )


def texture_pixels(source: str) -> tuple[int, int, list[int]]:
    pixels = _uint_array(source, "texture_crown_64x64_pixels")
    fmt = re.search(r"PocketOSSurfaceFormat::RGB565,\s*(\d+),\s*(\d+),", source)
    if not fmt:
        raise ValueError("Missing RGB565 texture surface dimensions")
    width, height = map(int, fmt.groups())
    if not 0 < width <= 4096 or not 0 < height <= 4096 or len(pixels) != width * height:
        raise ValueError("RGB565 texture length does not match dimensions")
    return width, height, pixels


def wordmark_pixels(source: str) -> tuple[int, int, list[int | None]]:
    width, height = (_scalar(source, key) for key in ("WIDTH", "HEIGHT"))
    transparent = _scalar(source, "BACKGROUND_INDEX")
    palette = _uint_array(source, "PALETTE")
    if len(palette) != 16 or not 0 <= transparent < 16:
        raise ValueError("Wrong RLE palette or background index")
    if not 0 < width <= 4096 or not 0 < height <= 4096:
        raise ValueError("Wrong RLE dimensions")
    slices = re.findall(r"\{(\d+),\s*(\d+),\s*SLICE_(\d+)_RLE\s*,", source)
    if not slices:
        raise ValueError("Missing wordmark slices")
    pixels: list[int | None] = [None] * (width * height)
    previous_right = 0
    used = set()
    for left, right, number in slices:
        left, right, number = int(left), int(right), int(number)
        if not previous_right <= left < right <= width or number in used:
            raise ValueError("Overlapping, repeated or out-of-range wordmark slices")
        used.add(number)
        previous_right = right
        slice_width = right - left
        required = slice_width * height
        samples = []
        for packed in _uint_array(source, f"SLICE_{number}_RLE"):
            count, index = packed >> 4, packed & 15
            if count == 0 or count > required - len(samples):
                raise ValueError("Invalid RLE run length")
            color = None if index == transparent else palette[index]
            samples.extend([color] * count)
        if len(samples) != required:
            raise ValueError("Truncated RLE slice")
        for y in range(height):
            pixels[y * width + left:y * width + right] = samples[
                y * slice_width:(y + 1) * slice_width
            ]
    if used != set(map(int, re.findall(r"\bSLICE_(\d+)_RLE\[", source))):
        raise ValueError("Unreferenced wordmark slice")
    return width, height, pixels


def pixel_paths(width: int, height: int, pixels: list[int | None]) -> str:
    """Create compound rectangle paths per exact color.

    A row run extends vertically only when the next row contains the exact
    same x span and RGB565 value. Every source cell belongs to at most one
    rectangle; None cells remain transparent.
    """
    if width <= 0 or height <= 0 or len(pixels) != width * height:
        raise ValueError("Incorrect pixel grid dimensions")
    rectangles = defaultdict(list)
    active = {}

    def finish(key, top, bottom):
        color, left, right = key
        rectangles[color].append((left, top, right, bottom))

    for y in range(height):
        row = pixels[y * width:(y + 1) * width]
        current = {}
        x = 0
        while x < width:
            left, color = x, row[x]
            x += 1
            while x < width and row[x] == color:
                x += 1
            if color is not None:
                key = (color, left, x)
                current[key] = active.pop(key, y)
        for key, top in active.items():
            finish(key, top, y)
        active = current
    for key, top in active.items():
        finish(key, top, height)
    result = []
    for color, rects in sorted(rectangles.items()):
        d = " ".join(f"M{l} {t} H{r} V{b} H{l} Z"
                     for l, t, r, b in sorted(rects, key=lambda a: (a[1], a[0], a[3], a[2])))
        result.append(f'<path fill="{rgb565_hex(color)}" shape-rendering="crispEdges" d="{d}"/>')
    return "\n".join(result)


def _float_table(source: str, name: str, columns: int) -> list[tuple[str, ...]]:
    match = re.search(rf"\b{name}\[\]\s*=\s*\{{(.*?)\}}\s*;", source, re.S)
    if not match:
        raise ValueError(f"Missing vector crown table {name}")
    result = []
    for row in re.findall(r"\{([^{}]+)\}", match[1]):
        values = tuple(part.strip().removesuffix("f") for part in row.split(","))
        if len(values) != columns or any(
                not re.fullmatch(r"-?\d+(?:\.\d+)?", value) for value in values):
            raise ValueError(f"Malformed vector crown {name} row")
        result.append(values)
    if not result:
        raise ValueError(f"Empty vector crown table {name}")
    return result


def native_crown(source: str) -> str:
    """Preserve native Silk's actual 64-unit polygon and jewel circles."""
    outline = _float_table(source, "outline", 2)
    jewels = _float_table(source, "jewels", 3)
    if len(outline) < 3 or len(jewels) != 3:
        raise ValueError("Unexpected crown outline or jewel count")
    colors = ("#931616", "#996329", "#388522")
    d = "M" + " L".join(f"{x} {y}" for x, y in outline) + " Z"
    result = [f'<path fill="#000000" fill-rule="evenodd" d="{d}"/>']
    result += [f'<circle cx="{x}" cy="{y}" r="{r}" fill="{color}"/>'
               for (x, y, r), color in zip(jewels, colors)]
    return "\n".join(result)


def original_crown(svg_source: str) -> str:
    """Copy the approved design's Bezier path and circles using original transforms."""
    svg = "{http://www.w3.org/2000/svg}"
    root = ET.fromstring(svg_source)
    if root.tag != svg + "svg" or not root.attrib.get("viewBox", "").startswith("0 0 "):
        raise ValueError("Unexpected approved crown viewbox")
    output = []

    def walk(element, transforms):
        tag = element.tag.removeprefix(svg)
        if tag in ("svg", "g"):
            here = transforms + ([element.attrib["transform"]]
                                 if "transform" in element.attrib else [])
            for child in element:
                walk(child, here)
        elif tag in ("path", "circle"):
            style = dict(pair.split(":", 1) for pair in element.attrib["style"].split(";")
                         if ":" in pair)
            if set(("fill", "fill-opacity", "stroke")) - style.keys() or (
                    style["stroke"] != "none" or style["fill-opacity"] != "1"):
                raise ValueError("Unexpected approved crown paint")
            attr = {"fill": style["fill"]}
            if transforms:
                attr["transform"] = " ".join(transforms)
            for name in (("d",) if tag == "path" else ("cx", "cy", "r")):
                attr[name] = element.attrib[name]
            attrs = " ".join(f'{key}="{escape(value, quote=True)}"'
                             for key, value in attr.items())
            output.append(f"<{tag} {attrs}/>")
        elif tag == "defs" and not len(element):
            return
        else:
            raise ValueError(f"Unexpected approved crown element: {tag}")

    walk(root, [])
    if len(output) != 4:
        raise ValueError("Unexpected approved crown geometry")
    return "\n".join(output)


def image_sections(root: Path) -> list[tuple[str, list[tuple[str, str, int, int, str]]]]:
    """Return sections of (stable id, label, width, height, local SVG markup)."""
    source_dir = root / "src/resources/images"
    crown_source = (source_dir / "crown_vector.h").read_text()
    approved = (root / "design/PocketOS_crown.svg").read_text()
    width, height, pixels = texture_pixels(
        (source_dir / "texture_crown_64x64.h").read_text())
    crowns = [
        ("image-crown-native", "Native vector crown", 64, 64, native_crown(crown_source)),
        ("image-crown-original", "Original crown · Bezier", 123, 123, original_crown(approved)),
        ("image-crown-texture", "Crown texture · RGB565 64×64",
         width, height, pixel_paths(width, height, pixels)),
    ]
    marks = []
    for identifier, label, filename in (
            ("image-boot-wordmark", "Boot wordmark · 512×115", "pocketos_boot_logo_rle.h"),
            ("image-boot-wordmark-compact", "Compact boot wordmark · 160×36",
             "pocketos_boot_logo_compact_rle.h")):
        width, height, pixels = wordmark_pixels((source_dir / filename).read_text())
        marks.append((identifier, label, width, height, pixel_paths(width, height, pixels)))
    return [("Crown artwork", crowns), ("Boot wordmarks", marks)]
