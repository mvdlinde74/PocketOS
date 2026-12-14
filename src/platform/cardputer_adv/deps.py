# Reuse the exact dependency and Xtensa RAITH image builders from Demo.
Import("env")
from pathlib import Path
import subprocess
root = Path(env.subst("$PROJECT_DIR")) / ".pio" / "demo-deps"
root.mkdir(parents=True, exist_ok=True)
demo = root / "demo"
revision = "459c9fabc9bf0221f3f61367e2a2a23c059c7b6b"
if not (demo / ".git").is_dir():
    subprocess.check_call(["git","clone","--no-checkout","https://github.com/vincentteuben/Demo.git",str(demo)])
if subprocess.call(["git","-C",str(demo),"checkout","--detach",revision]):
    subprocess.check_call(["git","-C",str(demo),"fetch","origin",revision])
    subprocess.check_call(["git","-C",str(demo),"checkout","--detach",revision])
for name in ("deps.py","cardputer_raith.py"):
    script = demo / "scripts" / name
    exec(compile(script.read_text(encoding="utf-8"), str(script), "exec"), globals())

# show.cpp includes spectacle.h from Demo/src.
env.Append(CPPPATH=[str(demo / "src"), str(demo / "web")])

# KEHMRA uses RASTA's concrete Display API, not the hardware contract.
# Give the pinned RASTA headers priority over the contract headers.
# Remove the existing entry first: SCons may deduplicate include paths.
rasta_include = str(root / "rasta/include")
env.Replace(CPPPATH=[rasta_include] + [p for p in env.get("CPPPATH", []) if str(p) != rasta_include])
