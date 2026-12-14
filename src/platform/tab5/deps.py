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
    ("raith", "vincentteuben/raith", "2b898bdc8c6e97e20e1117f926c9ad6364b671c7"),
    ("contracts", "vincentteuben/PocketOS-Contracts", "b84042492a00d497d0939b10d534b3abf23e6bcb"),
    ("demo", "vincentteuben/Demo", "feb7fc88fff3d32fe24fcd611228af8198f533fc"),
    ("rasta", "vincentteuben/rasta", "c614e76c3ce530ec45152298b553bc685d46770a"),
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
