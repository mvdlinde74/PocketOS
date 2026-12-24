#!/usr/bin/env python3
"""Embed only the actual compiler-generated ATUM, RAITH and PocketOS images."""
import base64
import pathlib
import sys
sys.dont_write_bytecode = True
from build_identity import checkout_identity, label_markup

out = pathlib.Path(sys.argv[1])
here = pathlib.Path(__file__).parent
html = (here / "pocketos.html").read_text()
html = html.replace("/* HOST */", (here / "host.js").read_text())
hidpi = "--hidpi" in sys.argv
if hidpi:
    # Render only real high-resolution guest/RAITH pixels; do not upscale an M
    # framebuffer in JavaScript. Public/default M remains an exact 800x480 build.
    html = html.replace('width="800" height="480"', 'width="1600" height="960"')
    html = html.replace('Original 800×480', 'Native 1600×960')
    html = html.replace('href="./hidpi.html">Native HiDPI (1600×960)', 'href="./index.html">Standard (800×480)')
commit, state = checkout_identity(here.parents[3].resolve())
assert html.count("@build.identity@") == 1
html = html.replace("@build.identity@", label_markup(commit, state, "1600×960" if hidpi else "800×480"))
crown = here.parents[3] / "license" / "crown.svg"
html = html.replace("@public.crown@", "data:image/svg+xml;base64," + base64.b64encode(crown.read_bytes()).decode("ascii"))
for name in ("burner.wasm", "raith.img", "pocketos.img"):
    token = "@" + name + "@"
    assert html.count(token) == 1
    html = html.replace(token, base64.b64encode((out / name).read_bytes()).decode("ascii"))
(out / "pocketos.html").write_text(html)
