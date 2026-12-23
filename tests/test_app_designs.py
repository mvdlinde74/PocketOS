"""Every editable app sheet is validated; --render also rasterizes its screens.

The SVG and the runtime are independent representations. This suite checks
the document contract and rendered SVG geometry, not runtime pixel parity.
The Foundation fixtures exercise actual RGB565 rendering separately.
"""
import argparse
import ctypes
import ctypes.util
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
APPS = ROOT / "src" / "apps"
SVG = "{http://www.w3.org/2000/svg}"
BASE_SECTIONS = {"identity", "controls", "capabilities", "responsive", "states"}
RENDER = False


def app_sheets():
    # Every compiled application source directory owns exactly one sheet.
    return sorted({source.parent / "design.svg" for source in APPS.glob("*/*.cpp")})


def read_sheet(path):
    doc = ET.parse(path).getroot()
    boxes = []
    for group in doc.findall(SVG + "g"):
        if not group.get("id", "").startswith("screen-"):
            continue
        coords = tuple(map(float, group.attrib["data-screen-box"].split()))
        boxes.append((group, coords))
    return doc, boxes


class CairoPng:
    """Read the actual raster using Cairo, already a dependency of librsvg."""
    def __init__(self, path):
        library = ctypes.util.find_library("cairo")
        if not library:
            raise RuntimeError("SVG raster test requires libcairo")
        self.lib = ctypes.CDLL(library)
        def signature(name, args, restype):
            fn = getattr(self.lib, name)
            fn.argtypes = args
            fn.restype = restype
            return fn
        p = ctypes.c_void_p
        integer = ctypes.c_int
        self.surface = signature("cairo_image_surface_create_from_png", [ctypes.c_char_p], p)(str(path).encode())
        self.destroy = signature("cairo_surface_destroy", [p], None)
        try:
            if signature("cairo_surface_status", [p], integer)(self.surface):
                raise ValueError(f"Could not decode {path}")
            self.w = signature("cairo_image_surface_get_width", [p], integer)(self.surface)
            self.h = signature("cairo_image_surface_get_height", [p], integer)(self.surface)
            self.stride = signature("cairo_image_surface_get_stride", [p], integer)(self.surface)
            self.data = signature("cairo_image_surface_get_data", [p], ctypes.POINTER(ctypes.c_uint8))(self.surface)
        except Exception:
            self.destroy(self.surface)
            raise

    def close(self):
        self.destroy(self.surface)

    def pixel(self, x, y):
        if not (0 <= x < self.w and 0 <= y < self.h):
            raise IndexError((x, y))
        offset = y * self.stride + x * 4
        # Cairo ARGB32/RGB24 stores native-endian pixels.
        return int.from_bytes(bytes(self.data[offset:offset + 4]), sys.byteorder) & 0xFFFFFF


class AppDesignTests(unittest.TestCase):
    def test_every_app_owns_self_contained_light_dark_and_responsive_screens(self):
        sheets = app_sheets()
        self.assertGreater(len(sheets), 0)
        for path in sheets:
            with self.subTest(app=path.parent.name):
                self.assertTrue(path.is_file(), f"Missing design sheet: {path}")
                if not path.is_file():
                    continue
                doc, boxes = read_sheet(path)
                self.assertEqual(doc.tag, SVG + "svg")
                self.assertEqual(doc.get("data-pocketos-app"), path.parent.name)
                view = tuple(map(float, doc.attrib["viewBox"].split()))
                self.assertEqual(len(view), 4)
                self.assertEqual(view[:2], (0, 0))
                self.assertGreater(min(view[2:]), 0)
                all_ids = [element.attrib["id"] for element in doc.iter() if "id" in element.attrib]
                self.assertEqual(len(all_ids), len(set(all_ids)), "duplicate SVG IDs")
                groups = {g.get("id") for g in doc.findall(SVG+"g")}
                self.assertTrue(BASE_SECTIONS <= groups, BASE_SECTIONS - groups)
                for element in doc.iter():
                    self.assertNotIn(element.tag, [SVG + name for name in ("script", "image", "foreignObject")])
                    for key, value in element.attrib.items():
                        if key.endswith("href"):
                            self.assertTrue(value.startswith("#"), "external SVG reference")
                        self.assertFalse(key.lower().startswith("on"), "SVG event handler")
                        self.assertFalse(re.search(r"url\(\s*['\"]?(?:https?:|file:|data:)", value), "external SVG URL")
                self.assertTrue(boxes, "no screen groups")
                variants = {}
                reference_slugs = set()
                for group, box in boxes:
                    x, y, w, h = box
                    self.assertGreater(min(w, h), 12)
                    self.assertGreaterEqual(x, 0)
                    self.assertGreaterEqual(y, 0)
                    self.assertLessEqual(x + w, view[2])
                    self.assertLessEqual(y + h, view[3])
                    self.assertRegex(group.attrib["data-background"], r"^#[0-9a-fA-F]{6}$")
                    slug, theme, profile = (group.attrib["data-"+k] for k in ("screen", "theme", "profile"))
                    self.assertIn(theme, ("light", "dark"))
                    self.assertIn(profile, ("reference", "portrait", "landscape", "xs"))
                    self.assertGreater(len(list(group.iter())), 4, "placeholder screen")
                    variants.setdefault(slug, set()).add((profile, theme))
                    if profile == "reference":
                        reference_slugs.add(slug)
                self.assertTrue(reference_slugs, "missing reference profiles")
                for slug in reference_slugs:
                    self.assertTrue({("reference", "light"), ("reference", "dark")} <= variants[slug],
                                    f"{slug} must have light and dark reference views")
                profiles = {profile for items in variants.values() for profile, _ in items}
                self.assertTrue({"portrait", "landscape", "xs"} <= profiles, "missing responsive screen samples")

    def test_all_svg_screens_rasterize_with_background_and_visible_content(self):
        if not RENDER:
            self.skipTest("run with --render for actual SVG raster checks")
        rsvg, inkscape = shutil.which("rsvg-convert"), shutil.which("inkscape")
        self.assertTrue(rsvg or inkscape, "Install librsvg2-bin (rsvg-convert) or Inkscape")
        screens = 0
        with tempfile.TemporaryDirectory(prefix="pocketos-design-") as temp:
            env = os.environ.copy()
            # Fontconfig-aware renderers must use the exact in-tree face, not
            # a machine-specific sans-serif fallback or a similarly named font.
            if shutil.which("fc-match") and Path("/etc/fonts/fonts.conf").exists():
                config = Path(temp) / "fonts.conf"
                root = ET.Element("fontconfig")
                ET.SubElement(root, "cachedir").text = str(Path(temp) / "font-cache")
                ET.SubElement(root, "dir").text = str(ROOT / "design")
                ET.ElementTree(root).write(config, encoding="utf-8", xml_declaration=True)
                env["FONTCONFIG_FILE"] = str(config)
                face = subprocess.check_output(
                    ["fc-match", "-f", "%{file}", "PocketOS-SemiBold:weight=demibold"],
                    text=True, env=env)
                self.assertEqual(Path(face).read_bytes(),
                                 (ROOT / "design/PocketOS-SemiBold.ttf").read_bytes(),
                                 "SVG rasterizer must resolve the checked-in font")
            for path in app_sheets():
                with self.subTest(app=path.parent.name):
                    doc, boxes = read_sheet(path)
                    png = Path(temp) / "sheet.png"
                    if rsvg:
                        subprocess.run([rsvg, "-o", str(png), str(path)], check=True,
                                       stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
                    else:
                        subprocess.run([inkscape, str(path), "--export-type=png",
                                        f"--export-filename={png}"], check=True,
                                       stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
                    image = CairoPng(png)
                    try:
                        _, _, vw, vh = map(float, doc.attrib["viewBox"].split())
                        def sample(x, y):
                            return image.pixel(int(x * image.w / vw), int(y * image.h / vh))
                        for group, (x, y, w, h) in boxes:
                            with self.subTest(screen=group.attrib["id"]):
                                screens += 1
                                bg = int(group.attrib["data-background"][1:], 16)
                                # Independent markup contract: inset margin is
                                # always blank. Different themes use their
                                # declared background color.
                                self.assertEqual(sample(x + 5, y + 5), bg)
                                # Sample the interior on an evenly spaced grid;
                                # reject blank or fully clipped reference views.
                                colors = {sample(x + col*w/12, y + row*h/12)
                                          for col in range(1, 12) for row in range(1, 12)}
                                self.assertTrue(any(color != bg for color in colors),
                                                "rendered screen contains no visible content")
                    finally:
                        image.close()
        print(f"Rasterized {screens} design screens across {len(app_sheets())} app sheets.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--render", action="store_true", help="also validate real SVG raster output")
    args, unittest_args = parser.parse_known_args()
    RENDER = args.render
    unittest.main(argv=[sys.argv[0], *unittest_args])
