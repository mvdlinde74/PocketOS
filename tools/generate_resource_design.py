"""Refresh and verify the PocketOS resource design sheet (no runtime SVG parser).

Launcher paths are authored in the existing SVG. The other sections are lossless
editable vector views of existing runtime resources, not replacement artwork.
Their canonical source remains the native resource tables.
"""
import argparse
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape, quoteattr

from extract_launcher_icons import MASTER, ROOT, SVG, extract, validate_placement
from resource_design_icons import icon_sections, palette_sections
from resource_design_fonts import font_sections
from resource_design_images import image_sections
from design_font_metrics import FAMILY, text_advance

WIDTH = 1440
MARGIN = 40
INK = "#000000"
LABEL = "#253240"
MUTED = "#536374"
REFERENCE_ID = "resource-reference"


def svg_text(x, y, value, size=14, color=LABEL, anchor="start", bold=False):
    weight = ' font-weight="600"'
    if anchor not in ("start", "middle", "end"):
        raise ValueError(f"unsupported text anchor: {anchor}")
    if anchor != "start":
        x = fmt(float(x) - text_advance(value, size) / (2 if anchor == "middle" else 1))
    return (f'<text x="{x}" y="{y}" text-anchor="start" font-family="{FAMILY}" '
            f'font-size="{size}" fill="{color}"{weight}>{escape(value)}</text>')


def heading(y, text):
    return [svg_text(MARGIN, y, text, 25, LABEL, bold=True),
            f'<path id="preview-rule-{y}" d="M{MARGIN} {y+13} H{WIDTH-MARGIN}" '
            'stroke="#d6dde4" stroke-width="1" fill="none"/>']


def fmt(value):
    return f"{value:.6f}".rstrip("0").rstrip(".") or "0"


def label_parts(label):
    # The complete asset name/advance remains in the group's title. Keep all
    # visible grid captions short, and show both numeric palette encodings.
    if " / " in label:
        parts = label.split(" / ")
        return parts[:1] + [" · ".join(parts[1:])]
    if " · " in label and "U+" in label:
        parts = label.split(" · ")
        return parts[:2]
    return [label]


def grid(title, entries, y, cols, row_height, size, *, palette=False, wide=False):
    lines = heading(y, title)
    cell = (WIDTH-2*MARGIN)/cols
    y += 28
    for i, (identifier, label, w, h, markup) in enumerate(entries):
        if w <= 0 or h <= 0:
            raise ValueError(f"{identifier}: invalid entry dimensions")
        col, row = i % cols, i // cols
        cx = MARGIN + (col+0.5)*cell
        top = y + row*row_height
        limit_w = cell-36 if palette or wide else min(size, cell-20)
        scale = min(limit_w/w, size/h)
        draw_w, draw_h = w*scale, h*scale
        tx = cx-draw_w/2
        ty = top+(size-draw_h)/2
        lines.append(f'<g id={quoteattr(identifier)} transform="translate({fmt(tx)} {fmt(ty)}) scale({fmt(scale)})">')
        # Some font helpers include their own <title> with the original metrics.
        if not markup.startswith("<title>"):
            lines.append(f"<title>{escape(label)}</title>")
        lines.append(markup)
        lines.append("</g>")
        for line, text in enumerate(label_parts(label)):
            lines.append(svg_text(fmt(cx), top+size+20+line*16, text,
                                  12 if cols >= 12 else 14,
                                  LABEL if line == 0 else MUTED, "middle", line == 0))
    return lines, y+((len(entries)+cols-1)//cols)*row_height+32


def reference_sections(root):
    # All embedded visual system-resource classes, plus the active theme slots.
    return palette_sections(root)+icon_sections(root)+font_sections(root)+image_sections(root)


def render(root, launcher):
    launcher_entries = [
        (identifier, identifier, 24, 24,
         f'<path d={quoteattr(path)} fill="none" stroke="#000000" stroke-width="1.7" '
         'stroke-linecap="round" stroke-linejoin="round"/>')
        for identifier, path in launcher
    ]
    content = [
        "<title>PocketOS resource design master</title>",
        "<desc>Editable monochrome launcher paths, native 1bpp icon masks, "
        "actual glyphs, RGB565 theme defaults, and embedded image artwork. "
        "No raster images are embedded. Non-launcher sections mirror native sources.</desc>",
        svg_text(MARGIN, 55, "PocketOS Resource Master", 40, LABEL, bold=True),
        svg_text(MARGIN, 90, "Loose vectors · Native system resources · Light / dark themes", 17, MUTED),
    ]
    # Palette first so the real theme colors are visible immediately, but the
    # launcher groups remain direct SVG children for the established extractor.
    sections=reference_sections(root)
    references=[]
    y=145
    for title, entries in sections[:2]:
        section, y=grid(title, entries, y, 6, 125, 68, palette=True)
        references.extend(section)
    section, y=grid("Launcher symbols · 36 monochrome paths · 24-unit grid", launcher_entries,
                    y, 9, 122, 76)
    content.extend(section)
    for title, entries in sections[2:]:
        if title.startswith("Native 1bpp"):
            cols, row_height, size = 9, 128, 80
        elif title.startswith("PocketOS SemiBold"):
            cols, row_height, size = 16, 95, 48
        elif title.startswith("Clock"):
            cols, row_height, size = 12, 118, 74
        elif title.startswith("Crown"):
            cols, row_height, size = 3, 250, 190
        else:
            cols, row_height, size = 2, 200, 125
        section, y=grid(title, entries, y, cols, row_height, size,
                        wide=title.startswith("Boot wordmarks"))
        references.extend(section)
    content.append(f'<g id="{REFERENCE_ID}">')
    content.extend(references)
    content.append("</g>")
    height=y+25
    # One white artboard, no individual icon plates or colored launcher tiles.
    lines=['<?xml version="1.0" encoding="UTF-8"?>',
           f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{height}" viewBox="0 0 {WIDTH} {height}">',
           f'<rect id="preview-background" width="{WIDTH}" height="{height}" fill="#ffffff"/>',
           *content, '</svg>']
    return ("\n".join(lines)+"\n").encode("utf-8")


def geometry(element):
    """Compare local vector content independently of sheet/entry placement."""
    return (element.tag, tuple(sorted(element.attrib.items())),
            (element.text or "").strip(), tuple(geometry(child) for child in element))


def check_references(root, actual):
    actual_svg=ET.fromstring(actual)
    ref=actual_svg.find(f"{SVG}g[@id='{REFERENCE_ID}']")
    if ref is None:
        raise ValueError("missing native resource reference section; run --refresh")
    actual_entries={node.get("id"):node for node in ref.iter(f"{SVG}g") if node.get("id")}
    expected={}
    for _, entries in reference_sections(root):
        for identifier,label,w,h,body in entries:
            if identifier in expected:
                raise ValueError(f"duplicate expected resource ID: {identifier}")
            # Only the actual vector geometry and font metrics are canonical,
            # not the section placement or preview labels on the artboard.
            if not body.startswith("<title>"):
                body=f"<title>{escape(label)}</title>"+body
            expected[identifier]=ET.fromstring(f'<g xmlns="http://www.w3.org/2000/svg">{body}</g>')
    actual_entries.pop(REFERENCE_ID,None)
    if actual_entries.keys()!=expected.keys():
        raise ValueError("native resource IDs changed or missing; run --refresh")
    for identifier, exp in expected.items():
        validate_placement(actual_entries[identifier].get("transform"))
        if tuple(geometry(x) for x in actual_entries[identifier]) != tuple(geometry(x) for x in exp):
            raise ValueError(f"{identifier}: native reference differs from actual resource; "
                             "review edits and run --refresh only when ready")
    if any(node.tag==SVG+"image" for node in actual_svg.iter()):
        raise ValueError("raster image embedded in vector resource master")
    return len(expected)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    modes=parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--refresh", action="store_true", help="rebuild references from C++, retaining launcher paths")
    modes.add_argument("--check", action="store_true", help="verify resource geometry without writing")
    parser.add_argument("--input", type=Path, default=MASTER)
    args=parser.parse_args()
    try:
        actual=args.input.read_bytes()
        launcher=extract(actual)
        if args.refresh:
            updated=render(ROOT,launcher)
            check_references(ROOT,updated)
            if extract(updated)!=launcher:
                raise ValueError("resource layout changed launcher geometry")
            if updated!=actual:
                args.input.write_bytes(updated)
        count=check_references(ROOT,args.input.read_bytes())
        print(f"Resource design master | {len(launcher)} launcher + {count} native visual entries | verified")
    except (OSError,ValueError,ET.ParseError) as error:
        print(f"Resource design master: {error}",file=sys.stderr)
        return 1
    return 0


if __name__=="__main__":
    sys.exit(main())
