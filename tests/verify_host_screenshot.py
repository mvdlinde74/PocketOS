"""Independently verify the exact PNG screenshot against captured RGB565 PPM."""
import pathlib
import struct
import zlib

FRAME_NAMES = (
    "launcher.ppm", "fountain.ppm", "hello.ppm", "spectacle.ppm",
    "riddim-pattern.ppm", "riddim-mixer.ppm", "resource-preview.ppm",
    "screenshot-reference.ppm",
)
WIDTH, HEIGHT = 1280, 720
RGB5 = bytes((value << 3) | (value >> 2) for value in range(32))
RGB6 = bytes((value << 2) | (value >> 4) for value in range(64))


def verify_ppm(path, width=WIDTH, height=HEIGHT):
    """Require the exact P6 layout and RGB565-expanded channel values."""
    path = pathlib.Path(path)
    header = f"P6\n{width} {height}\n255\n".encode("ascii")
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + width * height * 3:
        raise ValueError(f"{path.name}: invalid PPM geometry or length")
    pixels = data[len(header):]
    if (pixels[0::3].translate(None, RGB5)
            or pixels[1::3].translate(None, RGB6)
            or pixels[2::3].translate(None, RGB5)):
        raise ValueError(f"{path.name}: non-RGB565 channel value")


def verify_frame_set(directory, width=WIDTH, height=HEIGHT):
    directory = pathlib.Path(directory)
    for name in FRAME_NAMES:
        verify_ppm(directory / name, width, height)
    print(f"Hosted frame set: {len(FRAME_NAMES)} native {width}x{height} RGB565 PPMs PASS")


def verify(directory, width=WIDTH, height=HEIGHT):
    directory=pathlib.Path(directory)
    png=(directory/"screenshots/screenshot-000001.png").read_bytes()
    if png[:8]!=b"\x89PNG\r\n\x1a\n":
        raise ValueError("PNG signature")
    offset=8
    data=bytearray()
    header=False
    ended=False
    while offset<len(png):
        if offset+12>len(png):
            raise ValueError("truncated PNG chunk")
        n,kind=struct.unpack_from(">I4s",png,offset)
        if offset+12+n>len(png):
            raise ValueError("truncated PNG data")
        body=png[offset+8:offset+8+n]
        if zlib.crc32(kind+body)!=struct.unpack_from(">I",png,offset+8+n)[0]:
            raise ValueError("PNG CRC mismatch")
        if kind==b"IHDR":
            if header or struct.unpack(">IIBBBBB",body)!=(width,height,8,2,0,0,0):
                raise ValueError("PNG geometry")
            header=True
        elif kind==b"IDAT":
            data.extend(body)
        elif kind==b"IEND":
            if n or offset+12!=len(png):
                raise ValueError("PNG end")
            ended=True
        offset+=12+n
    if not header or not ended:
        raise ValueError("missing PNG chunks")
    raw=zlib.decompress(data)
    stride = width * 3 + 1
    if len(raw)!=height*stride or any(raw[y*stride] for y in range(height)):
        raise ValueError("unexpected PNG scanlines")
    ppm=(directory/"screenshot-reference.ppm").read_bytes()
    if ppm!=f"P6\n{width} {height}\n255\n".encode("ascii")+b"".join(raw[y*stride+1:(y+1)*stride] for y in range(height)):
        raise ValueError("PNG differs from presented RGB565")
    print("F7 PNG independently decoded and matches RGB565 display PASS")
    verify_frame_set(directory, width, height)

if __name__=="__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", default=".")
    parser.add_argument("--width", type=int, default=WIDTH)
    parser.add_argument("--height", type=int, default=HEIGHT)
    args = parser.parse_args()
    if (args.width, args.height) not in ((1280, 720), (1920, 1080)):
        parser.error("unsupported desktop profile")
    verify(args.directory, args.width, args.height)
