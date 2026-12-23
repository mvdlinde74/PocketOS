"""Image design export: test every actual source pixel without an SVG rasterizer."""

from pathlib import Path
import re
import sys
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from resource_design_images import (image_sections, pixel_paths, rgb565_hex,
                                    texture_pixels, wordmark_pixels)

SOURCE = ROOT / "src/resources/images"


def rasterize_paths(markup, width, height):
    """Independent oracle: each rectangle subpath covers a complete pixel range."""
    result = [None] * (width * height)
    for path in ET.fromstring("<svg>" + markup + "</svg>"):
        assert path.tag == "path"
        color = path.attrib["fill"]
        assert re.fullmatch(r"#[a-f0-9]{6}", color)
        # Invert the normal RGB565 expansion by rounding to nearest channel.
        r, g, b = [int(color[n:n + 2], 16) for n in (1, 3, 5)]
        value = (round(r * 31 / 255) << 11 |
                 round(g * 63 / 255) << 5 |
                 round(b * 31 / 255))
        d = path.attrib["d"]
        rects = re.findall(r"M(\d+) (\d+) H(\d+) V(\d+) H(\d+) Z", d)
        assert " ".join(f"M{l} {t} H{r} V{b} H{left} Z"
                        for l, t, r, b, left in rects) == d
        for l, t, r, b, left in (map(int, row) for row in rects):
            assert l == left and 0 <= l < r <= width and 0 <= t < b <= height
            for y in range(t, b):
                for x in range(l, r):
                    pos = y * width + x
                    assert result[pos] is None, (x, y)
                    result[pos] = value
    return result


def independent_wordmark(header):
    """Unpack the original RLE stream with a separate per-pixel index formula."""
    width = int(re.search(r"WIDTH = (\d+);", header)[1])
    height = int(re.search(r"HEIGHT = (\d+);", header)[1])
    palette = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]+",
                header.split("PALETTE[16] = {", 1)[1].split("}", 1)[0])]
    background = int(re.search(r"BACKGROUND_INDEX = (\d+);", header)[1])
    result = [None] * (width * height)
    for sl in re.findall(r"\{(\d+), (\d+), SLICE_(\d+)_RLE,", header):
        left, right, number = map(int, sl)
        array = header.split(f"SLICE_{number}_RLE[", 1)[1].split("{", 1)[1].split("}", 1)[0]
        offset = 0
        for packed in map(int, re.findall(r"\d+", array)):
            color_index = packed % 16
            for _ in range(packed // 16):
                y, x = divmod(offset, right - left)
                if color_index != background:
                    result[y * width + x + left] = palette[color_index]
                offset += 1
        assert offset == height * (right - left)
    return width, height, result


class ResourceImageDesignTests(unittest.TestCase):
    def test_expansion_known_rgb565_values_and_invertibility(self):
        for value, expected in [(0, "#000000"), (0xf800, "#ff0000"),
                                (0x07e0, "#00ff00"), (0x001f, "#0000ff"),
                                (0xffff, "#ffffff"), (0x8410, "#838183")]:
            self.assertEqual(rgb565_hex(value), expected)
        colors = {rgb565_hex(color) for color in range(0x10000)}
        self.assertEqual(len(colors), 0x10000)
        with self.assertRaises(ValueError):
            rgb565_hex(-1)

    def test_hand_authored_fixture(self):
        black, red = 0, 0xf800
        pixels = [None, black, black, red,
                  None, black, black, red,
                  black, None, red, red]
        actual = pixel_paths(4, 3, pixels)
        expected = ('<path fill="#000000" shape-rendering="crispEdges" '
                    'd="M1 0 H3 V2 H1 Z M0 2 H1 V3 H0 Z"/>\n'
                    '<path fill="#ff0000" shape-rendering="crispEdges" '
                    'd="M3 0 H4 V2 H3 Z M2 2 H4 V3 H2 Z"/>')
        self.assertEqual(actual, expected)
        self.assertEqual(rasterize_paths(actual, 4, 3), pixels)
        self.assertEqual(pixel_paths(2, 1, [None, None]), "")

    def test_real_texture_exactly_preserved(self):
        source = (SOURCE / "texture_crown_64x64.h").read_text()
        expected = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{4}", source)]
        width, height, pixels = texture_pixels(source)
        self.assertEqual((width, height, len(pixels)), (64, 64, 4096))
        self.assertEqual(pixels, expected)
        self.assertEqual(rasterize_paths(pixel_paths(width, height, pixels), width, height),
                         expected)
        self.assertEqual(expected[0], 0xffff)
        self.assertIn(0, expected)

    def test_real_wordmarks_every_pixel_and_transparency(self):
        for name, dimensions in (("pocketos_boot_logo_rle.h", (512, 115)),
                                 ("pocketos_boot_logo_compact_rle.h", (160, 36))):
            with self.subTest(name=name):
                source = (SOURCE / name).read_text()
                width, height, expected = independent_wordmark(source)
                self.assertEqual((width, height), dimensions)
                self.assertEqual(wordmark_pixels(source), (width, height, expected))
                self.assertEqual(rasterize_paths(pixel_paths(width, height, expected),
                                                 width, height), expected)
                self.assertIn(None, expected)
                self.assertTrue(any(value is not None for value in expected))

    def test_rle_rejects_bad_fixture(self):
        header = """WIDTH = 3; HEIGHT = 2; BACKGROUND_INDEX = 0;
                    PALETTE[16] = {0xffff,0x0000,0x001f,0x0003,0x0004,0x0005,
                        0x0006,0x0007,0x0008,0x0009,0x000a,0x000b,0x000c,0x000d,0x000e,0x000f};
                    SLICE_0_RLE[3] = {16, 33, 18};
                    {1, 3, SLICE_0_RLE, count};"""
        self.assertEqual(wordmark_pixels(header), (3, 2, [None, None, 0, None, 0, 0x001f]))
        for bad in (header.replace("16, 33, 18", "0, 33, 18"),
                    header.replace("16, 33, 18", "16, 17, 18"),
                    header.replace("16, 33, 18", "16, 33, 50"),
                    header.replace("{1, 3, SLICE_", "{1, 4, SLICE_")):
            with self.assertRaises(ValueError):
                wordmark_pixels(bad)

    def test_sections_include_original_geometry_and_no_raster_embedding(self):
        sections = image_sections(ROOT)
        entries = {entry[0]: entry for _, items in sections for entry in items}
        self.assertEqual(set(entries), {"image-crown-native", "image-crown-original",
                                        "image-crown-texture", "image-boot-wordmark",
                                        "image-boot-wordmark-compact"})
        for identifier, label, width, height, markup in entries.values():
            self.assertTrue(label)
            self.assertGreater(width, 0)
            self.assertGreater(height, 0)
            for element in ET.fromstring("<svg>" + markup + "</svg>"):
                self.assertIn(element.tag, ("path", "circle"))
        native = ET.fromstring("<svg>" + entries["image-crown-native"][4] + "</svg>")
        self.assertTrue(native[0].attrib["d"].startswith("M47.26973 16.73019 L46.43269"))
        self.assertEqual([node.attrib["fill"] for node in native],
                         ["#000000", "#931616", "#996329", "#388522"])
        self.assertEqual(native[1].attrib["r"], "2.11267")
        original = ET.fromstring("<svg>" + entries["image-crown-original"][4] + "</svg>")
        self.assertIn(" C ", original[0].attrib["d"])
        self.assertEqual(original[1].attrib["cx"], "22.780704")


if __name__ == "__main__":
    unittest.main()
