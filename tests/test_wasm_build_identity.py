"""Check build provenance without a network or a WASM toolchain."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RUNNER = ROOT / "src/platform/atum/interactive"
sys.path.insert(0, str(RUNNER))
from build_identity import checkout_identity, label_markup, require_public_identity


class BuildIdentity(unittest.TestCase):
    def test_git_clean_dirty_and_archive(self):
        with tempfile.TemporaryDirectory() as temp:
            repo = Path(temp)
            self.assertEqual(checkout_identity(repo), ("unknown", "unversioned"))
            def git(*args):
                return subprocess.check_output(["git", "-C", temp, *args], stderr=subprocess.DEVNULL, text=True).strip()
            git("init", "-q")
            git("-c", "user.name=Identity Test", "-c", "user.email=test@example.invalid", "commit", "--allow-empty", "-qm", "fixture")
            sha = git("rev-parse", "HEAD")
            self.assertEqual(checkout_identity(repo), (sha, "clean"))
            (repo / "untracked").write_text("change")
            self.assertEqual(checkout_identity(repo), (sha, "dirty"))
            git("add", "untracked")
            self.assertEqual(checkout_identity(repo), (sha, "dirty"))
            git("-c", "user.name=Identity Test", "-c", "user.email=test@example.invalid", "commit", "-qm", "tracked")
            sha = git("rev-parse", "HEAD")
            (repo / "untracked").write_text("modified")
            self.assertEqual(checkout_identity(repo), (sha, "dirty"))
            sub = repo / "archive"
            sub.mkdir()
            self.assertEqual(checkout_identity(sub), ("unknown", "unversioned"))

    def test_publication_rejects_mismatches(self):
        sha = "0123456789abcdef0123456789abcdef01234567"
        for size in ("800×480", "1600×960"):
            with self.subTest(size=size):
                clean = label_markup(sha, "clean", size).encode()
                require_public_identity(clean, sha, size)
                self.assertIn(b'0123456789ab</code>', clean)
                for invalid in (b"", clean + clean, label_markup(sha, "dirty", size).encode(), label_markup("unknown", "unversioned", size).encode()):
                    with self.assertRaises(ValueError):
                        require_public_identity(invalid, sha, size)
                with self.assertRaises(ValueError):
                    require_public_identity(clean, "a" * 40, size)
                with self.assertRaises(ValueError):
                    require_public_identity(clean, sha, "1600×960" if size == "800×480" else "800×480")

    def test_stage_manifest_matches_both_embedded_labels_and_bytes(self):
        sha = "0123456789abcdef0123456789abcdef01234567"
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            standard = root / "pocketos.html"
            hi = root / "hidpi/pocketos.html"
            hi.parent.mkdir()
            for path, size, dims in ((standard, "800×480", 'width="800" height="480"'), (hi, "1600×960", 'width="1600" height="960"')):
                path.write_text('<html data-public-boot="false"><canvas '+dims+'></canvas>'+label_markup(sha, "clean", size)+'</html>', encoding="utf-8")
            site = root / "site"
            env = {**os.environ, "GITHUB_SHA": sha, "GITHUB_RUN_ID": "42"}
            cmd = [sys.executable, str(RUNNER / "stage-public.py"), str(standard), str(site)]
            subprocess.run(cmd, check=True, env=env)
            for manifest_name, html_name, size in (("boot.json", "index.html", "800×480"), ("hidpi.json", "hidpi.html", "1600×960")):
                manifest = json.loads((site / manifest_name).read_text())
                data = (site / html_name).read_bytes()
                self.assertEqual(manifest["source_commit"], sha)
                self.assertEqual(manifest["sha256"], hashlib.sha256(data).hexdigest())
                require_public_identity(data, sha, size)
            hi.write_text(hi.read_text().replace(sha, "a" * 40))
            rejected = subprocess.run(cmd, env=env, capture_output=True)
            self.assertNotEqual(rejected.returncode, 0)
            self.assertIn(b"Runner build identity does not match", rejected.stderr)

    def test_portable_runners_embed_their_own_identity(self):
        # Fixture payloads exercise packaging only, never WASM execution.
        commit, state = checkout_identity(ROOT)
        for size, flags in (("800×480", []), ("1600×960", ["--hidpi"])):
            with self.subTest(size=size), tempfile.TemporaryDirectory() as temp:
                for name in ("burner.wasm", "raith.img", "pocketos.img"):
                    (Path(temp) / name).write_bytes(b"fixture")
                subprocess.run([sys.executable, str(RUNNER / "render.py"), temp, *flags], check=True, env={**os.environ, "PYTHONDONTWRITEBYTECODE": "1"})
                data = (Path(temp) / "pocketos.html").read_bytes()
                self.assertEqual(data.count(label_markup(commit, state, size).encode()), 1)
                self.assertNotIn(b"@build.identity@", data)
                self.assertIn(f'width="{size.split("×")[0]}" height="{size.split("×")[1]}"'.encode(), data)


if __name__ == "__main__":
    unittest.main()
