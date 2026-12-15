"""Convert a binary PPM (P6, maxval 255) to PocketOS P565."""
import argparse
import pathlib
import struct
import sys

MAX_DIMENSION = 1024
MAX_PIXELS = 65536 // 2
MAX_HEADER = 4096
MAX_INPUT = MAX_HEADER + 3 * MAX_PIXELS
SPACE = b" \t\r\n\v\f"


def convert(data):
    pos = 0

    def token():
        nonlocal pos
        while pos < len(data) and pos < MAX_HEADER:
            if data[pos] in SPACE:
                pos += 1
            elif data[pos] == 35:
                end = data.find(b"\n", pos, MAX_HEADER)
                if end < 0:
                    raise ValueError("unterminated PPM comment")
                pos = end + 1
            else:
                break
        start = pos
        while pos < len(data) and pos < MAX_HEADER and data[pos] not in SPACE and data[pos] != 35:
            pos += 1
        if start == pos or pos >= MAX_HEADER:
            raise ValueError("invalid or oversized PPM header")
        return data[start:pos]

    if len(data) > MAX_INPUT or token() != b"P6":
        raise ValueError("expected bounded binary P6 PPM")
    values = [token() for _ in range(3)]
    if any(not v.isdigit() or len(v) > 4 for v in values):
        raise ValueError("invalid PPM dimensions or maxval")
    width, height, maximum = map(int, values)
    if maximum != 255 or not (1 <= width <= MAX_DIMENSION and 1 <= height <= MAX_DIMENSION):
        raise ValueError("expected maxval 255 and dimensions 1..1024")
    count = width * height
    if count > MAX_PIXELS:
        raise ValueError("texture exceeds 64 KiB decoded payload budget")
    if pos >= len(data) or data[pos] not in SPACE:
        raise ValueError("missing PPM raster separator")
    # Consume exactly one separator (or CRLF where length proves it).
    # Never strip leading whitespace bytes from the binary raster.
    pos += 1
    if len(data) - pos == count * 3 + 1 and data[pos-1:pos+1] == b"\r\n":
        pos += 1
    if len(data) - pos != count * 3:
        raise ValueError("PPM raster length mismatch")
    output = bytearray(struct.pack("<4sHH", b"P565", width, height))
    for i in range(pos, len(data), 3):
        r, g, b = data[i:i+3]
        output.extend(struct.pack("<H", ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)))
    return bytes(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    try:
        if args.input.resolve() == args.output.resolve():
            raise ValueError("input and output must be distinct")
        with args.input.open("rb") as source:
            data = source.read(MAX_INPUT + 1)
        payload = convert(data)
        # Exclusive output: no accidental replacement of existing assets.
        with args.output.open("xb") as target:
            target.write(payload)
    except (OSError, ValueError) as error:
        print(f"P565: {error}", file=sys.stderr)
        return 1
    print(f"P565 | {len(payload)-8} decoded bytes | {args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
