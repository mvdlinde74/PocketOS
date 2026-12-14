# Pinned RAITH P4 display driver and normalized Display/Touch contracts.
Import("env")
from pathlib import Path
import subprocess

root = Path(env.subst("$PROJECT_DIR")) / ".pio" / "tab5-deps"
root.mkdir(parents=True, exist_ok=True)
for name, repo, revision in (
    ("raith", "raith", "2b898bdc8c6e97e20e1117f926c9ad6364b671c7"),
    ("contracts", "PocketOS-Contracts", "b84042492a00d497d0939b10d534b3abf23e6bcb"),
):
    path = root / name
    if not (path / ".git").is_dir():
        subprocess.check_call(["git", "clone", "--no-checkout", "https://github.com/vincentteuben/" + repo + ".git", str(path)])
    if subprocess.call(["git", "-C", str(path), "checkout", "--detach", revision]):
        subprocess.check_call(["git", "-C", str(path), "fetch", "origin", revision])
        subprocess.check_call(["git", "-C", str(path), "checkout", "--detach", revision])
    if subprocess.check_output(["git", "-C", str(path), "rev-parse", "HEAD"], text=True).strip() != revision:
        raise RuntimeError("Unexpected revision: " + name)
env.Append(CPPPATH=[str(root / "raith/include"), str(root / "contracts")])
