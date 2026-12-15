#!/usr/bin/env python3
"""Rasterize the official SVG at the desktop splash's physical width.
No third-party Python modules. Inkscape or rsvg-convert supplies SVG rendering.
"""
import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

def png_rows(path):
    data = path.read_bytes()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError("not a PNG")
    pos, compressed = 8, bytearray()
    while pos < len(data):
        n = struct.unpack_from(">I", data, pos)[0]
        kind, payload = data[pos+4:pos+8], data[pos+8:pos+8+n]
        pos += n + 12
        if kind == b"IHDR":
            w,h,depth,color,comp,filt,interlace = struct.unpack(">IIBBBBB",payload)
            if depth != 8 or color not in (2,6) or comp or filt or interlace:
                raise ValueError("expected noninterlaced 8-bit RGB/RGBA PNG")
        elif kind == b"IDAT":
            compressed.extend(payload)
        elif kind == b"IEND":
            break
    channels = 4 if color == 6 else 3
    stride = w*channels
    raw = zlib.decompress(compressed)
    if len(raw) != h*(stride+1):
        raise ValueError("unexpected PNG size")
    prev = bytearray(stride)
    for y in range(h):
        start = y*(stride+1)
        mode = raw[start]
        row = bytearray(raw[start+1:start+1+stride])
        for i in range(stride):
            a = row[i-channels] if i>=channels else 0
            b = prev[i]
            c = prev[i-channels] if i>=channels else 0
            if mode==1: p=a
            elif mode==2: p=b
            elif mode==3: p=(a+b)//2
            elif mode==4:
                p0=a+b-c
                pa,pb,pc=abs(p0-a),abs(p0-b),abs(p0-c)
                p=a if pa<=pb and pa<=pc else b if pb<=pc else c
            elif mode==0: p=0
            else: raise ValueError("unsupported PNG filter")
            row[i]=(row[i]+p)&255
        prev=row
        yield w,h,channels,row

def generate(svg, dest, width):
    if shutil.which("fc-match"):
        face=subprocess.check_output(["fc-match","-f","%{family}","FreeSans:style=Bold"],text=True)
        if "FreeSans" not in face:
            raise RuntimeError("FreeSans Bold is required (fonts-freefont-ttf)")
    with tempfile.TemporaryDirectory() as tmp:
        png=pathlib.Path(tmp)/"banner.png"
        if shutil.which("inkscape"):
            subprocess.run(["inkscape",str(svg),"--export-type=png",
                            "--export-filename="+str(png),"--export-width="+str(width)],check=True)
        elif shutil.which("rsvg-convert"):
            subprocess.run(["rsvg-convert","-w",str(width),"-o",str(png),str(svg)],check=True)
        else:
            raise RuntimeError("install inkscape or librsvg2-bin")
        runs=[]
        for w,h,ch,row in png_rows(png):
            if w!=width or h<=0 or h>1024:
                raise ValueError("unexpected splash dimensions")
            last=None
            count=0
            for x in range(w):
                i=x*ch
                r,g,b=row[i:i+3]
                if ch==4:
                    a=row[i+3]
                    r,g,b=((v*a+253*(255-a)+127)//255 for v in (r,g,b))
                c=((r>>3)<<11)|((g>>2)<<5)|(b>>3)
                if c!=last and count:
                    runs.append((count<<16)|last)
                    count=0
                last=c
                count+=1
            if count:
                runs.append((count<<16)|last)
        with dest.open("w") as out:
            out.write("#pragma once\n#include <stdint.h>\nnamespace pocketos_native_boot {\n")
            out.write(f"inline constexpr int width={w}, height={h};\n")
            out.write("inline constexpr uint32_t runs[]={\n")
            for i in range(0,len(runs),12):
                out.write(",".join(f"0x{v:08x}u" for v in runs[i:i+12])+",\n")
            out.write("};\n}\n")
        print(f"PocketOS SVG splash: {w}x{h}, {len(runs)} RGB565 runs")

if __name__=="__main__":
    generate(pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]),int(sys.argv[3]))
