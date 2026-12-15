"""Independently verify the exact PNG screenshot against captured RGB565 PPM."""
import pathlib
import struct
import zlib

def verify(directory):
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
            if header or struct.unpack(">IIBBBBB",body)!=(1280,720,8,2,0,0,0):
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
    if len(raw)!=720*(1280*3+1) or any(raw[y*3841] for y in range(720)):
        raise ValueError("unexpected PNG scanlines")
    ppm=(directory/"screenshot-reference.ppm").read_bytes()
    if ppm!=b"P6\n1280 720\n255\n"+b"".join(raw[y*3841+1:(y+1)*3841] for y in range(720)):
        raise ValueError("PNG differs from presented RGB565")
    print("F7 PNG independently decoded and matches RGB565 display PASS")

if __name__=="__main__":
    import sys
    verify(sys.argv[1] if len(sys.argv)>1 else ".")
