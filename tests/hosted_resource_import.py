"""Offline asset maintenance acceptance for a built PocketOS hosted executable."""
import hashlib
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()
converter = pathlib.Path(__file__).resolve().parents[1] / "tools/ppm_to_p565.py"

with tempfile.TemporaryDirectory() as work:
    root = pathlib.Path(work)
    disk = root / "pocketos-files.rfs"

    def run(*args, expected=0, contains=None):
        p = subprocess.run([str(exe), *args], cwd=root,
                           capture_output=True, text=True, timeout=30)
        assert p.returncode == expected, (args, p.returncode, p.stdout, p.stderr)
        if contains:
            assert contains in p.stdout, p.stdout

    def digest():
        return hashlib.sha256(disk.read_bytes()).digest()

    def fixture(name, data):
        (root / name).write_bytes(data)
        return name

    # No ATUM installation required; a failed import must not create storage.
    bad = fixture("bad.p565", b"P565" + struct.pack("<HH", 2, 2) + b"x")
    run("--import-resource", "texture", bad, expected=3)
    assert not disk.exists()
    good = fixture("good.p565", b"P565" + struct.pack("<6H", 2, 2, 0xf800, 0x07e0, 0x001f, 0xffff))
    ppm = fixture("colors.ppm", b"P6\n2 2\n255\n" + bytes([255,0,0,0,255,0,0,0,255,255,255,255]))
    subprocess.run([sys.executable, str(converter), ppm, "converted.p565"], cwd=root, check=True, timeout=30)
    assert (root / "converted.p565").read_bytes() == (root / good).read_bytes()
    run("--import-resource", "texture", "converted.p565")
    run("--check-resource", "texture", contains="2 x 2 | 8 bytes")
    baseline = digest()
    for name, data in [
        ("magic.p565", b"XXXX" + struct.pack("<3H", 1, 1, 0)),
        ("zero.p565", b"P565" + struct.pack("<HH", 0, 1)),
        ("huge.p565", b"P565" + struct.pack("<HH", 1025, 1)),
        ("trailing.p565", b"P565" + struct.pack("<3H", 1, 1, 0) + b"x"),
    ]:
        run("--import-resource", "texture", fixture(name, data), expected=3)
        assert digest() == baseline
    run("--import-resource", "binary", fixture("too-big.bin", b"x" * 65529), expected=3)
    assert digest() == baseline
    run("--import-resource", "binary", fixture("exact.bin", b"x" * 65528))
    run("--check-resource", "binary", contains="65528 bytes")
    run("--check-resource", "texture", contains="2 x 2 | 8 bytes")
    run("--import-resource", "binary", fixture("small.bin", b"abc"))
    run("--check-resource", "binary", contains="3 bytes")
    run("--check-resource", "texture", contains="2 x 2 | 8 bytes")
    assert not (root / "raith-boot.bin").exists()

print("RESOURCE IMPORT | invalid rejection, exact budget, persistence and boot isolation PASS")
