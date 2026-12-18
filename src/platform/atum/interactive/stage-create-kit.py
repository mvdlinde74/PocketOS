#!/usr/bin/env python3
"""Publish a single-fetch, pinned public draft specification after Lab assembly."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import os

site, store, raith = map(Path, sys.argv[1:4])
root = Path(__file__).resolve().parents[4]
def revision(repo):
    return subprocess.check_output(["git", "-C", str(repo), "rev-parse", "HEAD"], text=True).strip()

store_rev, raith_rev = revision(store), revision(raith)
preview = json.loads((site / "create/preview.json").read_text())
assert preview["schema"] == "pocketos.preview-lab.v1"
assert preview["store_commit"] == store_rev
assert preview["sha256"] == hashlib.sha256((site / "create/index.html").read_bytes()).hexdigest()
assert raith_rev in (store / "vendor/README.md").read_text(), "RAITH checkout must match the pinned runner"

sources = {}
def source(repo, path, owner, rev):
    data = (repo / path).read_bytes()
    text = data.decode("utf-8")
    link = f"https://github.com/vincentteuben/{owner}/blob/{rev}/{path}"
    sources[link] = hashlib.sha256(data).hexdigest()
    return text, link
def section(text, start, end=None):
    assert text.count(start) == 1, start
    part = text[text.index(start):]
    if end:
        assert part.count(end) == 1, end
        part = part[:part.index(end)]
    return part.strip()
def block(title, text, link):
    return "\n## " + title + "\nSource: " + link + "\n\n" + text.strip() + "\n"

kit = (root / "doc/create-single-fetch.md").read_text(encoding="utf-8")
for marker, value in {
    "@os.commit@": os.environ["GITHUB_SHA"],
    "@store.commit@": store_rev,
    "@raith.commit@": raith_rev,
    "@preview.sha@": preview["sha256"],
}.items():
    assert kit.count(marker) == 1
    kit = kit.replace(marker, value)

api, api_link = source(raith, "llms.txt", "RAITH", raith_rev)
kit += block("RAITH graphics/input API (pinned source)", section(api, "## New application API (Micro and installed Crown)", "## Low-level ABI"), api_link)
kit += block("RAITH font API (pinned source)", section(api, "## Native font API (font-enabled Crown Micro)", "Hello World:"), api_link)
contrib, contrib_link = source(store, "CONTRIBUTING.md", "PocketOS-Store", store_rev)
kit += block("Store app file format", section(contrib, "## Supported v1 format", "## Review and inclusion"), contrib_link)
handoff, handoff_link = source(store, "BROWSER_PREVIEW.md", "PocketOS-Store", store_rev)
kit += block("Preview Lab transport and trust (complete source)", handoff, handoff_link)
journal, journal_link = source(store, "JOURNAL_FORMAT.md", "PocketOS-Store", store_rev)
kit += block("Archival journal requirements", section(journal, "## Vincent's Spark — mandatory chapter masthead", "## The PocketOS Chronicles — editorial contract"), journal_link)
spark, spark_link = source(store, "SPARK.txt", "PocketOS-Store", store_rev)
founder, founder_link = source(store, "FOUNDER_MESSAGE.txt", "PocketOS-Store", store_rev)
kit += "\n## Exact Spark source\nSource: " + spark_link + "\nCopy exactly between the fences (not the fences' surrounding prose):\n\n```\n" + spark.rstrip("\n") + "\n```\n"
kit += "\n## Exact founder message source\nSource: " + founder_link + "\n\n" + founder.rstrip("\n") + "\n"
mit, mit_link = source(root, "LICENSE", "PocketOS", os.environ["GITHUB_SHA"])
kit += block("MIT license source (use actual contributor copyright for original code; preserve existing notices when reusing material)", mit, mit_link)
kit += "\nEND DRAFT KIT\n"
assert len(kit.encode("utf-8")) <= 24576, "Keep the single-fetch kit within 24 KiB"
(site / "create-llms.txt").write_text(kit, encoding="utf-8")
(site / "create-kit.json").write_text(json.dumps({
    "schema": "pocketos.create-draft-kit.v1", "source_commit": os.environ["GITHUB_SHA"],
    "store_commit": store_rev, "raith_commit": raith_rev, "preview_sha256": preview["sha256"],
    "sha256": hashlib.sha256((site / "create-llms.txt").read_bytes()).hexdigest(), "sources": sources,
}, indent=2) + "\n")
