"""Exact vector-resource tests; no installed fonts or rendering library required."""
import pathlib
from fractions import Fraction
import re
import sys
import unittest
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from resource_design_fonts import (  # noqa: E402
    coverage_rectangles, decode_glyph_markup, fixed_decimal, font_sections,
    glyph_paths, rebuild_bitmap_atlas,
)


class MaskVectors(unittest.TestCase):
    def test_exact_hand_authored_three_level_fixture(self):
        samples = [[0, 1, 1, 0],
                   [0, 1, 1, 3],
                   [2, 2, 0, 3]]
        self.assertEqual(coverage_rectangles(samples, 1), [(1, 0, 3, 2)])
        self.assertEqual(coverage_rectangles(samples, 2), [(0, 2, 2, 3)])
        self.assertEqual(coverage_rectangles(samples, 3), [(3, 1, 4, 3)])
        identifier = "font-fixture"
        markup = glyph_paths(samples, identifier)
        self.assertEqual(markup,
                         '<path id="font-fixture-a1" fill="#000000" fill-opacity="0.3333333333333333" d="M1 0 H3 V2 H1 Z"/>'
                         '<path id="font-fixture-a2" fill="#000000" fill-opacity="0.6666666666666667" d="M0 2 H2 V3 H0 Z"/>'
                         '<path id="font-fixture-a3" fill="#000000" fill-opacity="1" d="M3 1 H4 V3 H3 Z"/>')
        self.assertEqual(decode_glyph_markup(identifier, 4, 3, markup), samples)
        self.assertEqual(rebuild_bitmap_atlas([(identifier, "fixture", 4, 3, markup)], 1, 1),
                         bytes([0b00010100, 0b00010111, 0b10100011]))

    def test_canonical_inverse_rejects_lossy_or_ambiguous_edits(self):
        valid = glyph_paths([[1, 2, 3, 0]], "symbol")
        malformed = (
            valid.replace("M0 0 H1", "M0 0 H5"),   # out of bounds
            valid.replace("M0 0 H1", "M0 0 H2"),   # overlaps other alpha
            valid.replace("M0 0 H1", "M0 0 Q1"),   # unsupported curve
            valid.replace('fill-opacity="1"', 'fill-opacity="0.8"'),
            valid.replace('id="symbol-a3"', 'id="symbol-a2"'),
        )
        for markup in malformed:
            with self.subTest(markup=markup), self.assertRaises(ValueError):
                decode_glyph_markup("symbol", 4, 1, markup)

    def test_font_mask_catalogue_and_every_packed_byte(self):
        sections = font_sections(ROOT)
        self.assertEqual([len(entries) for _, entries in sections], [96, 96, 12])
        for (title, entries), size, variant, width, height, byte_count in zip(
                sections[:2], (16, 32), ("small", "normal"), (16, 31), (17, 33), (6528, 24552)):
            with self.subTest(title=title):
                header = (ROOT / f"src/resources/fonts/font_freesans_2bpp_{size}px.h").read_text()
                # Independent extraction of raw byte tokens from the existing C++ atlas.
                original = bytes(int(bits, 2) for bits in re.findall(r"\b0b([01]{8})\b", header))
                self.assertEqual(len(original), byte_count)
                self.assertEqual(rebuild_bitmap_atlas(entries, 16, 6), original)
                self.assertEqual([entry[0] for entry in entries],
                                 [f"font-{variant}-u{codepoint:04x}" for codepoint in range(32, 128)])
                self.assertTrue(all(entry[2:4] == (width, height) for entry in entries))
                self.assertIn("SPACE", entries[0][1])
                self.assertNotIn("<path", entries[0][4])
                self.assertTrue(all("<path" in entry[4] for entry in entries[1:]))
                self.assertTrue(all("<text" not in entry[4] for entry in entries))
                # Independent read of each advance from the C++ resource.
                body = re.search(r"_sizes\[[^\]]+\] = \{([^}]+)\}", header).group(1)
                advances = [int(value) for value in re.findall(r"\d+", body)]
                self.assertEqual([int(entry[1].split("adv ")[1]) for entry in entries], advances)


class ClockVectors(unittest.TestCase):
    def test_fixed_point_has_exact_decimal_conversion(self):
        for number in (-6643, -1, 0, 1, 2, 256, 4140, 65535):
            self.assertEqual(Fraction(fixed_decimal(number)), Fraction(number, 256))

    def test_all_clock_contour_points_and_metrics_preserved(self):
        clock = font_sections(ROOT)[2][1]
        source = (ROOT / "src/resources/fonts/clock_outlines.h").read_text()
        points = [(int(x), int(y), move == "true")
                  for x, y, move in re.findall(r"\{(-?\d+),(-?\d+),(true|false)\}", source)]
        ranges = [tuple(map(int, row)) for row in re.findall(r"\{(\d+),(\d+),(\d+)\}", source)]
        self.assertEqual(len(clock), 12)
        self.assertEqual(len(ranges), 12)
        for entry, (first, count, advance), symbol in zip(clock, ranges, "0123456789:-"):
            identifier, label, width, height, markup = entry
            self.assertEqual((width, height), (advance, 32))
            self.assertIn(symbol, label)
            self.assertNotIn("<text", markup)
            svg = ET.fromstring("<g>" + markup + "</g>")
            path = svg.find("path")
            self.assertIsNotNone(path)
            self.assertEqual(path.get("fill-rule"), "nonzero")
            self.assertEqual(path.get("id"), identifier + "-outline")
            data = path.get("d")
            coords = []
            for op, x, y in re.findall(r"([ML])(-?[\d.]+) (-?[\d.]+)", data):
                coords.append((Fraction(x) * 256, (Fraction(y) - 26) * 256, op == "M"))
            self.assertEqual(coords, points[first:first + count])
            self.assertEqual(data.count("Z"), sum(move for _, _, move in coords))


if __name__ == "__main__":
    unittest.main()
