"""Regression tests for the dependency-free launcher SVG build-time compiler."""
import pathlib
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from extract_launcher_icons import (  # noqa: E402
    GENERATED, ICON_IDS, MASTER, SVG, extract, generate, normalize_path,
)

PATH = "M3 4 L21 4 L21 20 Z"
PRESENTATION = 'fill="none" stroke="#fff" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"'


def icon(identifier, data=PATH, placement="translate(40 50) scale(4)"):
    return f'<g id="{identifier}" transform="{placement}"><path d="{data}" {PRESENTATION}/></g>'


def sheet(groups=None):
    if groups is None:
        groups = [icon(identifier) for identifier in ICON_IDS]
    return ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1200 1200">'
            '<rect id="preview-tile" fill="#0878d1" width="100" height="100"/>'
            '<path id="preview-rule" d="M40 104 L1080 104"/>'
            '<text x="40" y="52">Preview only</text>'
            + "".join(groups) + '</svg>').encode("utf-8")


class PathNormalization(unittest.TestCase):
    def test_existing_absolute_geometry_is_unchanged(self):
        path = "M3 5 Q3 4 5 4 L19 4 C21 4 21 6 21 18 Z M10 8 L10 8"
        self.assertEqual(normalize_path(path), path)

    def test_svg_editor_syntax_normalizes_exactly(self):
        self.assertEqual(normalize_path("m3,4 18 0 v16 h-18 z"),
                         "M3 4 L21 4 L21 20 L3 20 Z")
        self.assertEqual(normalize_path("M3.0 4e0L+21 4.00 21,20z"), PATH)
        self.assertEqual(normalize_path("M3 3 l2-1 m2 2 l0 1"),
                         "M3 3 L5 2 M7 4 L7 5")

    def test_reflected_curve_controls_are_exact(self):
        self.assertEqual(normalize_path("M3 3 Q5 5 7 3 t4 0"),
                         "M3 3 Q5 5 7 3 Q9 1 11 3")
        self.assertEqual(normalize_path("M3 3 c2 0 3 2 4 2 s3 -2 5 0"),
                         "M3 3 C5 3 6 5 7 5 C8 5 10 3 12 5")
        self.assertEqual(normalize_path("M3 3 L5 5 T7 7"),
                         "M3 3 L5 5 Q5 5 7 7")

    def test_invalid_or_lossy_geometry_is_rejected(self):
        for path in ("", "L1 2", "M3 3", "M4 4 L3", "M4 4 L3 3,",
                     "M4 4 L3,,3", "M4 4 L3;3", "M4 4 L25 3",
                     "M4 4 L-1 3", "M4 4 L3.1 3", "M4 4 A2 2 0 0 1 5 5",
                     "M4 4 Q3 3 5.1 5", "M4 4 Z 5 5", "M4 4 L1e9999 1", "M4 4 L1e999999999999999999999 1"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                normalize_path(path)


class SVGExtraction(unittest.TestCase):
    def test_all_36_ids_and_stable_order(self):
        # The application's output order is independent of the sheet z-order.
        groups = [icon(identifier) for identifier in reversed(ICON_IDS)]
        extracted = extract(sheet(groups))
        self.assertEqual(len(extracted), 36)
        self.assertEqual(extracted, [(identifier, PATH) for identifier in ICON_IDS])
        self.assertEqual(generate(sheet()), generate(sheet(groups)))

    def test_placement_is_ignored_and_multiple_paths_combine(self):
        groups = [icon(identifier) for identifier in ICON_IDS]
        groups[0] = ('<g id="LAUNCHER" transform="matrix(4 0 0 4 40 50)" '
                     + PRESENTATION + '><path d="M3 4 L21 4"/>'
                     '<path d="M21 20 L3 20"/></g>')
        self.assertEqual(extract(sheet(groups))[0],
                         ("LAUNCHER", "M3 4 L21 4 M21 20 L3 20"))

    def test_missing_unknown_and_duplicate_ids_rejected(self):
        groups = [icon(identifier) for identifier in ICON_IDS]
        for malformed in (groups[:-1], groups + [icon("UNREGISTERED")],
                          groups + [groups[0]],
                          groups[:-1] + [groups[-1].replace('id="SPECTACLE"', 'id="VIDEO"')]):
            with self.subTest(group_count=len(malformed)), self.assertRaises(ValueError):
                extract(sheet(malformed))

    def test_unsupported_content_inside_icon_fails_closed(self):
        base = [icon(identifier) for identifier in ICON_IDS]
        invalid_groups = (
            base[0].replace('scale(4)', 'scale(4 2)'),
            base[0].replace('scale(4)', 'rotate(15)'),
            base[0].replace('<path ', '<path transform="translate(1 1)" '),
            base[0].replace('<path ', '<path clip-path="url(#clip)" '),
            base[0].replace('stroke-width="1.7"', 'stroke-width="2"'),
            base[0].replace('stroke-width="1.7"', ''),
            base[0].replace('stroke="#fff"', ''),
            base[0].replace('fill="none"', ''),
            base[0].replace('stroke-linecap="round"', ''),
            base[0].replace('stroke-linejoin="round"', ''),
            base[0].replace('stroke="#fff"', 'stroke="transparent"'),
            base[0].replace('fill="none"', 'fill="#fff"'),
            base[0].replace('stroke-linecap="round"', 'stroke-linecap="square"'),
            '<g id="LAUNCHER"><rect x="3" y="3" width="18" height="18"/></g>',
            '<g id="LAUNCHER"><g><path d="M3 3 L4 4"/></g></g>',
            '<g id="LAUNCHER"/>',
        )
        for malformed in invalid_groups:
            with self.subTest(group=malformed), self.assertRaises(ValueError):
                extract(sheet([malformed] + base[1:]))

    def test_root_inline_styles_inherit_but_stylesheets_and_orphans_fail(self):
        groups = [icon(identifier).replace(PRESENTATION, "") for identifier in ICON_IDS]
        inherited = sheet(groups).replace(b'viewBox="0 0 1200 1200">', (
            'viewBox="0 0 1200 1200" ' + PRESENTATION + '>').encode())
        self.assertEqual(extract(inherited), [(identifier, PATH) for identifier in ICON_IDS])
        for malformed in (
            sheet().replace(b'<rect id=', b'<style>path { display:none }</style><rect id=', 1),
            sheet().replace(b'viewBox="0 0 1200 1200">', b'viewBox="0 0 1200 1200" opacity="0">'),
            sheet().replace(b'id="preview-rule"', b'id="orphan-path"'),
        ):
            with self.subTest(data=malformed[:150]), self.assertRaises(ValueError):
                extract(malformed)

    def test_xml_and_wrong_namespace_rejected(self):
        for malformed in (b"<svg>", b"<svg/>", b"<!DOCTYPE svg []>" + sheet()):
            with self.subTest(data=malformed[:30]), self.assertRaises(ValueError):
                extract(malformed)

    def test_current_master_exactly_matches_committed_include(self):
        current = MASTER.read_bytes()
        groups = extract(current)
        self.assertEqual(len(groups), 36)
        self.assertEqual(generate(current), GENERATED.read_bytes())
        self.assertEqual(len({geometry for _, geometry in groups}), 36)
        root = ET.fromstring(current)
        self.assertEqual(sum(node.tag == SVG + "g" and node.get("id") in ICON_IDS
                             for node in root), 36)


class CommandLine(unittest.TestCase):
    def test_regeneration_and_stale_check_do_not_silently_write(self):
        with tempfile.TemporaryDirectory() as work:
            source = pathlib.Path(work) / "master.svg"
            output = pathlib.Path(work) / "paths.inc"
            source.write_bytes(sheet())
            command = [sys.executable, str(ROOT / "tools/extract_launcher_icons.py"),
                       "--input", str(source), "--output", str(output)]
            self.assertNotEqual(subprocess.run(command + ["--check"], capture_output=True).returncode, 0)
            self.assertFalse(output.exists())
            self.assertEqual(subprocess.run(command, capture_output=True).returncode, 0)
            original = output.read_bytes()
            self.assertEqual(original, generate(sheet()))
            self.assertEqual(subprocess.run(command + ["--check"], capture_output=True).returncode, 0)
            # Update one geometry and verify check reports stale without writing.
            updated = [icon("LAUNCHER", "M3 4 L20 4")] + [icon(i) for i in ICON_IDS[1:]]
            source.write_bytes(sheet(updated))
            self.assertNotEqual(subprocess.run(command + ["--check"], capture_output=True).returncode, 0)
            self.assertEqual(output.read_bytes(), original)
            self.assertEqual(subprocess.run(command, capture_output=True).returncode, 0)
            self.assertIn(b'{"LAUNCHER", "M3 4 L20 4"},', output.read_bytes())
            valid = output.read_bytes()
            source.write_bytes(b"<broken>")
            self.assertNotEqual(subprocess.run(command, capture_output=True).returncode, 0)
            self.assertEqual(output.read_bytes(), valid)


if __name__ == "__main__":
    unittest.main()
