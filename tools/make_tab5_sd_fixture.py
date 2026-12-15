"""Create offline, deterministic TAB5 SD acceptance fixtures in a NEW directory."""
import argparse
import hashlib
from pathlib import Path
import struct
import sys

def create(root):
    root = Path(root)
    # No existing directory, card, or file is modified. Copy fixtures manually.
    root.mkdir(exist_ok=False)
    width = height = 64
    pixels = bytearray()
    for y in range(height):
        for x in range(width):
            color = ((0xf800, 0x07e0), (0x001f, 0xffff))[y >= 32][x >= 32]
            pixels.extend(struct.pack("<H", color))
    texture = struct.pack("<4sHH", b"P565", width, height) + pixels
    binary = bytes(range(256))
    cases = {
        "valid/resources/texture.p565": texture,
        "valid/resources/data.bin": binary,
        "malformed/resources/texture.p565": b"BAD!" + texture[4:],
        "missing/resources/data.bin": binary,
    }
    for name, payload in cases.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("xb") as file:
            file.write(payload)
    manifest = "".join(hashlib.sha256(data).hexdigest() + "  " + name + "\n"
                       for name, data in sorted(cases.items()))
    with (root / "SHA256SUMS").open("x", encoding="ascii", newline="\n") as file:
        file.write(manifest)
    return root

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("new_directory", type=Path)
    args = parser.parse_args()
    try:
        create(args.new_directory)
    except OSError as exc:
        print(f"SD fixture: {exc}", file=sys.stderr)
        return 1
    print(f"SD fixtures created: {args.new_directory}. Copy one case's resources folder manually.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
