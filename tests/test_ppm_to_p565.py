"""Dependency-free regression tests for the PocketOS P565 converter."""
import pathlib
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from ppm_to_p565 import convert

class P565(unittest.TestCase):
    def test_primary_colors(self):
        src = b"P6\n# test\n2 2\n255\n" + bytes([255,0,0,0,255,0,0,0,255,255,255,255])
        self.assertEqual(convert(src), struct.pack("<4s6H",b"P565",2,2,0xf800,0x07e0,0x001f,0xffff))

    def test_binary_whitespace(self):
        for pixel in (b"\n\r ", b"#\n\x00"):
            for header in (b"P6\n1 1\n255\n", b"P6\r\n1 1\r\n255\r\n"):
                r,g,b = pixel
                self.assertEqual(convert(header+pixel)[8:], struct.pack("<H",(r>>3)<<11|(g>>2)<<5|(b>>3)))

    def test_exact_budget(self):
        self.assertEqual(len(convert(b"P6\n256 128\n255\n"+bytes(256*128*3))),65544)

    def test_bad_inputs(self):
        for data in (b"P3\n1 1\n255\n", b"P6\n0 1\n255\n", b"P6\n1025 1\n255\n",
                     b"P6\n256 129\n255\n", b"P6\n1 1\n256\n"+bytes(3),
                     b"P6\n1 1\n255\n"+bytes(2), b"P6\n1 1\n255\n"+bytes(4),
                     b"P6\n#"+b"x"*4096, b"P6\n1 1\n255"):
            with self.subTest(data=data[:30]), self.assertRaises(ValueError):
                convert(data)

    def test_cli_preserves_existing_output(self):
        with tempfile.TemporaryDirectory() as work:
            src = pathlib.Path(work)/"in.ppm"
            dst = pathlib.Path(work)/"out.p565"
            src.write_bytes(b"P6\n1 1\n255\n"+bytes(3))
            command = [sys.executable,str(ROOT/"tools/ppm_to_p565.py"),str(src),str(dst)]
            self.assertEqual(subprocess.run(command,capture_output=True).returncode,0)
            original = dst.read_bytes()
            self.assertNotEqual(subprocess.run(command,capture_output=True).returncode,0)
            self.assertEqual(dst.read_bytes(),original)

if __name__ == "__main__":
    unittest.main()
