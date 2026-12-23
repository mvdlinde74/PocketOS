#!/usr/bin/env python3
"""Stage only the exact compiled runner and public protocol for Pages."""
import hashlib
import html
import json
import os
from pathlib import Path
import sys
sys.dont_write_bytecode = True
from build_identity import require_public_identity

source = Path(sys.argv[1])
site = Path(sys.argv[2])
site.mkdir(parents=True, exist_ok=True)
root = Path(__file__).resolve().parents[4]
source_commit = os.environ["GITHUB_SHA"]
data = source.read_bytes()
require_public_identity(data, source_commit, "800×480")
marker = b'data-public-boot="false"'
assert data.count(marker) == 1
assert all(token not in data for token in (b'@burner.wasm@', b'@raith.img@', b'@pocketos.img@', b'@public.crown@'))
data = data.replace(marker, b'data-public-boot="true"', 1)
(site / "index.html").write_bytes(data)
# Independently compiled and qualified optional native high-resolution page.
# Fail closed rather than accidentally publishing an upscaled M framebuffer.
hi_source = source.parent / "hidpi" / source.name
if hi_source.is_file():
    hi = hi_source.read_bytes()
    require_public_identity(hi, source_commit, "1600×960")
    assert hi.count(marker) == 1
    assert b'width="1600" height="960"' in hi
    assert all(token not in hi for token in (b'@burner.wasm@', b'@raith.img@', b'@pocketos.img@', b'@public.crown@'))
    hi = hi.replace(marker, b'data-public-boot="true"', 1)
    (site / "hidpi.html").write_bytes(hi)
    (site / "hidpi.json").write_text(json.dumps({
        "schema": "pocketos.public-boot.v1",
        "url": "https://vincentteuben.github.io/PocketOS/hidpi.html",
        "source_commit": source_commit,
        "workflow_run": os.environ["GITHUB_RUN_ID"],
        "sha256": hashlib.sha256(hi).hexdigest(),
    }, indent=2) + "\n")

(site / "boot.json").write_text(json.dumps({
    "schema": "pocketos.public-boot.v1",
    "url": "https://vincentteuben.github.io/PocketOS/",
    "source_commit": source_commit,
    "workflow_run": os.environ["GITHUB_RUN_ID"],
    "sha256": hashlib.sha256(data).hexdigest(),
}, indent=2) + "\n")
for source_path, name in (("llms.txt", "llms.txt"), ("LICENSE", "LICENSE"), ("license/crown.svg", "crown.svg")):
    (site / name).write_bytes((root / source_path).read_bytes())
handoff = (root / "doc/create-handoff.txt").read_bytes()
ask_handoff = (root / "doc/ask-handoff.txt").read_bytes()
(site / "info.html").write_bytes((root / "doc/public-info.html").read_bytes())
(site / "testers.html").write_bytes((root / "doc/public-testers.html").read_bytes())
protocol = (root / "doc/public-protocol.html").read_text(encoding="utf-8")
for mode, content in (("create", handoff), ("ask", ask_handoff), ("boot", (root / "doc/boot-handoff.txt").read_bytes()), ("info", (root / "doc/info-handoff.txt").read_bytes())):
    marker = f"@{mode}.handoff@"
    assert protocol.count(marker) == 1
    (site / f"{mode}-handoff.txt").write_bytes(content)
    protocol = protocol.replace(marker, html.escape(content.decode("utf-8")))
(site / "protocol.html").write_text(protocol, encoding="utf-8")
# Tiny read-only LLM source-access POC, byte-for-byte, separate from Create.
burner = site / "llm-burner"
burner.mkdir(exist_ok=True)
for name in ("llms.txt", "prompt.txt"):
    content = (root / "poc" / "llm-burner" / name).read_bytes()
    assert 0 < len(content) <= 1024, "Keep the LLM BURNER tiny"
    (burner / name).write_bytes(content)
(site / ".nojekyll").touch()
