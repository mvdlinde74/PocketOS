#!/usr/bin/env python3
"""Pack real WASM BOOT images and embed them in the offline host."""
import base64
import pathlib
import struct
import sys
import zlib

out = pathlib.Path(sys.argv[1])
for name in ('raith', 'pocketos'):
    payload = (out / (name + '.wasm')).read_bytes()
    header = struct.pack('<4sHHIII', b'BOOT', 1, 4, len(payload), 0, zlib.crc32(payload))
    (out / (name + '.img')).write_bytes(header + payload)
if '--pack' in sys.argv:
    sys.exit(0)
here = pathlib.Path(__file__).parent
html = (here / 'fountain.html').read_text()
html = html.replace('/* HOST */', (here / 'host.js').read_text())
for name in ('burner.wasm', 'raith.img', 'pocketos.img'):
    token = '@' + name + '@'
    assert html.count(token) == 1
    html = html.replace(token, base64.b64encode((out / name).read_bytes()).decode('ascii'))
(out / 'fountain.html').write_text(html)
