# Reuse Demo's graphics dependencies and the qualified RAITH-Ports image builder.
Import("env")
from pathlib import Path
import subprocess
import hashlib
root = Path(env.subst("$PROJECT_DIR")) / ".pio" / "demo-deps"
root.mkdir(parents=True, exist_ok=True)
demo = root / "demo"
revision = "459c9fabc9bf0221f3f61367e2a2a23c059c7b6b"
if not (demo / ".git").is_dir():
    subprocess.check_call(["git","clone","--no-checkout","https://github.com/vincentteuben/Demo.git",str(demo)])
if subprocess.call(["git","-C",str(demo),"checkout","--detach",revision]):
    subprocess.check_call(["git","-C",str(demo),"fetch","origin",revision])
    subprocess.check_call(["git","-C",str(demo),"checkout","--detach",revision])
ports = root / "raith-ports"
ports_revision = "e33ec947f1d42eeda9ac65652f3b618b8b1b9451"
if not (ports / ".git").is_dir():
    subprocess.check_call(["git","clone","--no-checkout","https://github.com/vincentteuben/raith-ports.git",str(ports)])
if subprocess.call(["git","-C",str(ports),"checkout","--detach",ports_revision]):
    subprocess.check_call(["git","-C",str(ports),"fetch","origin",ports_revision])
    subprocess.check_call(["git","-C",str(ports),"checkout","--detach",ports_revision])
if subprocess.check_output(["git","-C",str(ports),"rev-parse","HEAD"],text=True).strip() != ports_revision:
    raise RuntimeError("Unexpected RAITH-Ports revision")
builder = ports / "targets/cardputer-adv/integration/pocketos_image.py"
raw = builder.read_bytes().replace(b"\r\n",b"\n")
digest = hashlib.sha1(b"blob "+str(len(raw)).encode()+b"\0"+raw).hexdigest()
if digest != "8ccc9de3ab34808e1dd3074d61b549c0a7d5b38f":
    raise RuntimeError("Cardputer image builder provenance mismatch")
print("CARDPUTER | RAITH-Ports image builder provenance PASS")
# Execute exactly the old pinned builder in the same PlatformIO globals.
for script in (demo / "scripts/deps.py", builder):
    exec(compile(script.read_text(encoding="utf-8"), str(script), "exec"), globals())

# show.cpp includes spectacle.h from Demo/src.
env.Append(CPPPATH=[str(demo / "src"), str(demo / "web")])

# KEHMRA uses RASTA's concrete Display API, not the hardware contract.
# Give the pinned RASTA headers priority over the contract headers.
# Remove the existing entry first: SCons may deduplicate include paths.
rasta_include = str(root / "rasta/include")
env.Replace(CPPPATH=[rasta_include] + [p for p in env.get("CPPPATH", []) if str(p) != rasta_include])
