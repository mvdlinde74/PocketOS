# Pinned dependencies for both PlatformIO and the independent host test.
from pathlib import Path
import subprocess
try:
    Import("env")
except NameError:
    env = None
project = Path(env.subst("$PROJECT_DIR")) if env is not None else Path(__file__).resolve().parents[3]
root = project / ".pio" / "tab5-deps"
root.mkdir(parents=True, exist_ok=True)
for name, repo, revision in (
    ("raith", "vincentteuben/raith", "0fb60831df176d2e57f39c3e7c7279b5a497ba0c"),
    ("contracts", "vincentteuben/PocketOS-Contracts", "dfc745064b8c35850cfd7b109e4a51248aeea5d0"),
    ("demo", "vincentteuben/Demo", "53b94e46a6ead9dd92e0c5e413f7dce9ba1b6c9d"),
    ("rasta", "vincentteuben/rasta", "624cc32cc7e5521e9ffc41d77cff378053fa0297"),
    ("kehmra", "vincentteuben/kehmra", "1930c98814d23299bdccf5d8e73a69babee9b294"),
    ("tinyxml2", "leethomason/tinyxml2", "10.0.0"),
):
    path = root / name
    if not (path / ".git").is_dir():
        subprocess.check_call(["git", "clone", "--no-checkout", "https://github.com/" + repo + ".git", str(path)])
    if subprocess.call(["git", "-C", str(path), "checkout", "--detach", revision]):
        subprocess.check_call(["git", "-C", str(path), "fetch", "origin", revision])
        subprocess.check_call(["git", "-C", str(path), "checkout", "--detach", revision])
    expected = subprocess.check_output(["git", "-C", str(path), "rev-parse", revision + "^{commit}"], text=True).strip()
    if subprocess.check_output(["git", "-C", str(path), "rev-parse", "HEAD"], text=True).strip() != expected:
        raise RuntimeError("Unexpected revision: " + name)
crown = (root / "kehmra/design/crown.svg").read_text(encoding="utf-8")
(root / "crown_svg.h").write_text('static const char crown_svg[] = R"CROWN_SVG(' + crown + ')CROWN_SVG";\n', encoding="utf-8")
if env is not None:
    env.Append(CPPPATH=[str(root / p) for p in ("raith/include","rasta/include","contracts","kehmra/include","tinyxml2","demo/src","demo/web")] + [str(root)])
