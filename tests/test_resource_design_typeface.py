"""Standard-library-only checks for the shared typeface and its consumers."""
import hashlib
from pathlib import Path
import struct
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
FONT = ROOT / "design/PocketOS-SemiBold.ttf"
SVG = "{http://www.w3.org/2000/svg}"
FAMILY = "PocketOS-SemiBold"

def u16(data, offset):
    return struct.unpack_from(">H", data, offset)[0]

def tables(data):
    entries = {}
    for i in range(u16(data, 4)):
        name, _, offset, size = struct.unpack_from(">4sIII", data, 12 + i * 16)
        if offset + size > len(data):
            raise ValueError(f"{name}: truncated")
        entries[name] = data[offset:offset+size]
    return entries

def font_names(data, platform_id=3, encoding_id=1, language_id=0x409):
    _, count, offset = struct.unpack_from(">HHH", data)
    result = {}
    for i in range(count):
        platform, encoding, lang, name, size, pos = struct.unpack_from(">6H", data, 6+12*i)
        if (platform, encoding, lang) == (platform_id, encoding_id, language_id):
            result[name] = data[offset+pos:offset+pos+size].decode("utf-16-be" if platform_id == 3 else "mac_roman")
    return result

def bmp_cmap(data):
    # TrueType BMP Unicode cmap format 4.
    for i in range(u16(data, 2)):
        _, _, pos = struct.unpack_from(">HHI", data, 4 + 8*i)
        if u16(data, pos) == 4:
            sub = data[pos:pos+u16(data, pos+2)]
            count = u16(sub, 6) // 2
            end, start, delta, ranges = 14, 16+2*count, 16+4*count, 16+6*count
            characters = set()
            for j in range(count):
                lo, hi = u16(sub, start+2*j), u16(sub, end+2*j)
                d, r = u16(sub, delta+2*j), u16(sub, ranges+2*j)
                for cp in range(lo, hi+1):
                    glyph = u16(sub, ranges+2*j+r+2*(cp-lo)) if r else cp
                    if glyph and (glyph+d) & 0xFFFF:
                        characters.add(cp)
            return characters
    raise ValueError("no BMP Unicode cmap")

class CanonicalTypeface(unittest.TestCase):
    def test_font_identity_weight_license_and_checksum(self):
        blob = FONT.read_bytes()
        self.assertEqual(blob[:4], b"\x00\x01\x00\x00")  # TrueType, not a renamed image
        padded = blob + b"\0" * (-len(blob) % 4)
        self.assertEqual(sum(v[0] for v in struct.iter_unpack(">I", padded)) & 0xFFFFFFFF, 0xB1B0AFBA)
        table = tables(blob)
        self.assertIn(b"glyf", table)
        self.assertIn(b"loca", table)
        self.assertEqual(u16(table[b"OS/2"], 4), 600)
        names = font_names(table[b"name"])
        mac = font_names(table[b"name"], 1, 0, 0)
        self.assertEqual(names[1], FAMILY)
        for name_id in (1, 4, 6, 16, 18):
            self.assertEqual(names[name_id], FAMILY)
            self.assertEqual(mac[name_id], FAMILY)
        self.assertEqual(names[2], "Regular")
        self.assertEqual(names[17], "Regular")
        self.assertEqual(names[5], "Version 1.001")
        self.assertEqual(mac[5], "Version 1.001")
        self.assertIn("GNU General Public License", names[13])
        self.assertIn("special exception", names[13])
        self.assertGreater(u16(table[b"maxp"], 4), 1000)

    def test_atlases_pin_exact_font_source(self):
        digest = hashlib.sha256(FONT.read_bytes()).hexdigest()
        for size in (16, 32):
            header = ROOT / f"src/resources/fonts/font_freesans_2bpp_{size}px.h"
            self.assertIn(f"// TTF SHA256: {digest}", header.read_text())

    def test_all_editable_app_and_master_labels_use_canonical_font_and_covered_characters(self):
        chars = bmp_cmap(tables(FONT.read_bytes())[b"cmap"])
        paths = sorted((ROOT / "src/apps").glob("*/design.svg")) + [ROOT / "design/PocketOS_Icons.svg"]
        self.assertGreater(len(paths), 30)
        for path in paths:
            for node in ET.parse(path).iter(SVG+"text"):
                with self.subTest(path=path.name, text=node.text):
                    self.assertEqual(node.get("font-family"), FAMILY)
                    self.assertEqual(node.get("font-weight"), "600")
                    self.assertEqual(node.get("text-anchor"), "start")
                    float(node.get("x"))
                    for ch in "".join(node.itertext()):
                        if not ch.isspace():
                            self.assertIn(ord(ch), chars, f"missing U+{ord(ch):04X}")

    def test_shared_design_master_uses_same_face(self):
        path = ROOT / "design/PocketOS_design.svg"
        for node in ET.parse(path).iter(SVG+"text"):
            self.assertEqual(node.get("font-family"), FAMILY)
            self.assertEqual(node.get("font-weight"), "600")
            self.assertEqual(node.get("text-anchor"), "start")
            self.assertIn("font-family:'PocketOS-SemiBold'", node.get("style", ""))
            for run in node.iter():
                self.assertNotIn("text-anchor:middle", run.get("style", ""))
                self.assertNotIn("text-anchor:end", run.get("style", ""))

if __name__ == "__main__":
    unittest.main()
