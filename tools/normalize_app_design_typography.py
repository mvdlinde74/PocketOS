#!/usr/bin/env python3
"""Normalize editable, flat app labels for iPad preview and Amadine.

Authoring only (Pillow with RAQM); FAST validates the resulting SVG without
Python graphics dependencies. Text, y, styling and other geometry stay intact.
"""
import argparse
from pathlib import Path
import re
import xml.etree.ElementTree as ET
from PIL import ImageFont

ROOT = Path(__file__).resolve().parents[1]
FAMILY = "PocketOS-SemiBold"
FONT = ROOT / "design" / (FAMILY + ".ttf")
LABEL = re.compile(r'<text\b[^>]*>[^<]*</text>')

def normalize(source, font):
    def edit(match):
        tag = match.group()
        node = ET.fromstring(tag)
        anchor = node.get("text-anchor", "start")
        if anchor not in ("start", "middle", "end"):
            raise ValueError(f"unsupported text anchor: {anchor}")
        if anchor != "start":
            width = font.getlength(" ".join((node.text or "").split())) * float(node.get("font-size")) / 1000
            x = float(node.get("x")) - width / (2 if anchor == "middle" else 1)
            offset = f"{x:.4f}".rstrip("0").rstrip(".") or "0"
            tag = re.sub(r'\bx="[^"]+"', f'x="{offset}"', tag, count=1)
            tag = tag.replace(f'text-anchor="{anchor}"', 'text-anchor="start"')
        return re.sub(r'font-family="[^"]+"', f'font-family="{FAMILY}"', tag, count=1)
    result, count = LABEL.subn(edit, source)
    root = ET.fromstring(result)
    texts = list(root.iter("{http://www.w3.org/2000/svg}text"))
    if count != len(texts) or any(t.get("font-family") != FAMILY or t.get("text-anchor") != "start" or t.get("font-weight") != "600" for t in texts):
        raise ValueError("unexpected nested or noncanonical text markup")
    return result

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", type=Path, nargs="*")
    args = parser.parse_args()
    font = ImageFont.truetype(str(FONT), 1000, layout_engine=ImageFont.Layout.RAQM)
    for path in args.paths or sorted((ROOT / "src/apps").glob("*/design.svg")):
        original = path.read_text()
        result = normalize(original, font)
        if original != result:
            path.write_text(result)
        print(path.relative_to(ROOT) if path.is_absolute() else path)
if __name__ == "__main__":
    main()
