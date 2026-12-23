"""Integration guard for the tile-free master, separate from renderer oracles."""
from pathlib import Path
import sys
import unittest
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from extract_launcher_icons import MASTER, SVG, extract, generate, GENERATED
from generate_resource_design import render, check_references, reference_sections


class ResourceMaster(unittest.TestCase):
    def test_all_visual_sections_exist_without_tiles_or_raster_images(self):
        actual=MASTER.read_bytes()
        doc=ET.fromstring(actual)
        self.assertEqual(len(extract(actual)),36)
        self.assertEqual(generate(actual),GENERATED.read_bytes())
        self.assertEqual([len(entries) for _,entries in reference_sections(ROOT)],
                         [6,6,19,96,96,12,3,2])
        self.assertEqual(check_references(ROOT,actual),240)
        self.assertFalse(any(node.tag==SVG+"image" for node in doc.iter()))
        self.assertFalse(any(node.get("id","").startswith("preview-tile-") for node in doc.iter()))
        for identifier,_ in extract(actual):
            group=doc.find(f"{SVG}g[@id='{identifier}']")
            self.assertIsNotNone(group)
            paths=group.findall(SVG+"path")
            self.assertTrue(paths)
            self.assertTrue(all(path.get("stroke")=="#000000" and path.get("fill")=="none"
                                for path in paths))

    def test_refresh_preserves_launcher_geometry_and_is_reproducible(self):
        actual=MASTER.read_bytes()
        paths=extract(actual)
        updated=render(ROOT,paths)
        self.assertEqual(extract(updated),paths)
        self.assertEqual(check_references(ROOT,updated),240)
        self.assertEqual(render(ROOT,extract(updated)),updated)

    def test_stale_reference_rejected_without_affecting_launcher(self):
        doc=ET.fromstring(MASTER.read_bytes())
        swatch=doc.find(f".//{SVG}g[@id='palette-LIGHT-BackgroundLow']/{SVG}path")
        swatch.set("fill","#ff0000")
        edited=ET.tostring(doc)
        self.assertEqual(extract(edited),extract(MASTER.read_bytes()))
        with self.assertRaisesRegex(ValueError,"native reference differs"):
            check_references(ROOT,edited)


if __name__=="__main__":
    unittest.main()
