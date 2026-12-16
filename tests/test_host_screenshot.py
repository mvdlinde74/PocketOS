"""Dependency-free regression tests for hosted capture validation."""
import pathlib
import struct
import zlib
import tempfile
import unittest
from unittest.mock import patch

from verify_host_screenshot import FRAME_NAMES, verify, verify_frame_set, verify_ppm


class HostedCaptureTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = pathlib.Path(self.temp.name)
        self.path = self.root / "frame.ppm"
        self.header = b"P6\n2 1\n255\n"
        self.pixels = bytes((255, 0, 8, 0, 4, 255))

    def test_valid_rgb565(self):
        self.path.write_bytes(self.header + self.pixels)
        verify_ppm(self.path, 2, 1)

    def test_wrong_geometry_or_payload(self):
        for data in (b"P6\n1 2\n255\n" + self.pixels,
                     self.header + self.pixels[:-1],
                     self.header + self.pixels + b"\0"):
            with self.subTest(data=data):
                self.path.write_bytes(data)
                with self.assertRaisesRegex(ValueError, "geometry or length"):
                    verify_ppm(self.path, 2, 1)

    def test_invalid_channel_values(self):
        for channel in range(3):
            pixels = bytearray(self.pixels)
            pixels[channel] = 1
            self.path.write_bytes(self.header + pixels)
            with self.subTest(channel=channel):
                with self.assertRaisesRegex(ValueError, "non-RGB565"):
                    verify_ppm(self.path, 2, 1)

    def test_all_expected_frames_checked(self):
        with patch("verify_host_screenshot.verify_ppm") as verify:
            verify_frame_set(self.root)
        self.assertEqual([call.args[0].name for call in verify.call_args_list],
                         list(FRAME_NAMES))
        self.assertEqual(len(set(FRAME_NAMES)), 8)

    def test_explicit_profile_geometry(self):
        def chunk(kind, body):
            return (struct.pack(">I", len(body)) + kind + body
                    + struct.pack(">I", zlib.crc32(kind + body)))

        screenshots = self.root / "screenshots"
        screenshots.mkdir()
        png = (b"\x89PNG\r\n\x1a\n"
               + chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 1, 8, 2, 0, 0, 0))
               + chunk(b"IDAT", zlib.compress(b"\0" + self.pixels))
               + chunk(b"IEND", b""))
        (screenshots / "screenshot-000001.png").write_bytes(png)
        for name in FRAME_NAMES:
            (self.root / name).write_bytes(self.header + self.pixels)
        verify(self.root, 2, 1)
        with self.assertRaisesRegex(ValueError, "PNG geometry"):
            verify(self.root, 1, 2)

    def test_missing_frame_rejected(self):
        with self.assertRaises(FileNotFoundError):
            verify_frame_set(self.root)


if __name__ == "__main__":
    unittest.main()
