"""Native x64 Windows PlatformIO build; no shell required."""
Import("env")
import os
import shutil
import subprocess
import urllib.request
import zipfile
from pathlib import Path

root = Path(env.subst("$PROJECT_DIR"))
deps = root / ".pio" / "windows-deps"
deps.mkdir(parents=True, exist_ok=True)
if os.name != "nt":
    raise RuntimeError("raith_windows requires Windows x64")
# Native PlatformIO uses an installed compiler. Prefer an existing UCRT64 or MinGW64 SDK.
candidates = [Path(p) for p in (os.environ.get("POCKETOS_MINGW_BIN", ""), r"C:\msys64\ucrt64\bin", r"C:\msys64\mingw64\bin") if p]
found = shutil.which("g++")
if found:
    candidates.insert(0, Path(found).parent)
compiler = None
for candidate in candidates:
    exe = candidate / "g++.exe"
    if exe.is_file():
        triple = subprocess.check_output([str(exe), "-dumpmachine"], text=True).strip()
        if triple.startswith("x86_64") and "mingw" in triple:
            compiler = candidate
            break
if compiler is None:
    raise RuntimeError("Install a Windows x64 MinGW GCC toolchain (e.g. MSYS2 UCRT64), or set POCKETOS_MINGW_BIN to its bin directory. No shell is required.")
env.PrependENVPath("PATH", str(compiler))
env.Replace(CC=str(compiler / "gcc.exe"), CXX=str(compiler / "g++.exe"), AR=str(compiler / "ar.exe"), RANLIB=str(compiler / "ranlib.exe"))
git = shutil.which("git")
if not git:
    raise RuntimeError("Git for Windows is required on PATH")
for name, repo, revision in [
    ("raith", "raith", "05df52d2e01fbe9e8cad8bddb98a14577cb905ec"),
    ("contracts", "PocketOS-Contracts", "063d75f391faf867a241f6aace271fb7f73f171f"),
    ("atum", "atum", "235cc76ee0e51faa3487a875a4f2c26d9e31c93a"),
]:
    path = deps / name
    if not (path / ".git").is_dir():
        subprocess.check_call([git, "clone", "--no-checkout", "https://github.com/vincentteuben/" + repo + ".git", str(path)])
    if subprocess.call([git, "-C", str(path), "checkout", "--detach", revision]):
        subprocess.check_call([git, "-C", str(path), "fetch", "origin", revision])
        subprocess.check_call([git, "-C", str(path), "checkout", "--detach", revision])
    if subprocess.check_output([git, "-C", str(path), "status", "--porcelain"], text=True).strip():
        raise RuntimeError("Modified pinned dependency: " + name)
version = "3.2.28"
sdk_root = deps / ("SDL3-" + version)
if not (sdk_root / ".complete").exists():
    sdk_root.mkdir(exist_ok=True)
    archive = deps / ("SDL3-" + version + ".zip")
    urllib.request.urlretrieve("https://github.com/libsdl-org/SDL/releases/download/release-" + version + "/SDL3-devel-" + version + "-mingw.zip", str(archive))
    with zipfile.ZipFile(archive) as z:
        z.extractall(sdk_root)
    (sdk_root / ".complete").touch()
sdk = next((p for p in sdk_root.rglob("x86_64-w64-mingw32") if (p / "include/SDL3/SDL.h").is_file() and (p / "lib/libSDL3.dll.a").is_file()), None)
if sdk is None:
    raise RuntimeError("SDL3 x64 SDK missing")
env.Append(CPPPATH=[str(deps), str(deps / "raith/include"), str(deps / "contracts"), str(deps / "atum/include"), str(sdk / "include")])
env.Append(LIBS=[env.File(str(sdk / "lib/libSDL3.dll.a"))])
env.Append(LINKFLAGS=["-static-libgcc", "-static-libstdc++"])
def copy_runtime(source, target, env):
    out = Path(str(target[0])).parent
    shutil.copy2(sdk / "bin/SDL3.dll", out / "SDL3.dll")
    for dll in ("libwinpthread-1.dll",):
        if (compiler / dll).is_file():
            shutil.copy2(compiler / dll, out / dll)
env.AddPostAction("$BUILD_DIR/${PROGNAME}$PROGSUFFIX", copy_runtime)
def run(source, target, env):
    executable = Path(env.subst("$BUILD_DIR/${PROGNAME}$PROGSUFFIX")).resolve()
    if not (executable.parent / "raith-boot.bin").exists():
        subprocess.check_call([str(executable), "--install"], cwd=executable.parent)
    subprocess.check_call([str(executable)], cwd=executable.parent)
env.AddCustomTarget("pocketos_run", "$BUILD_DIR/${PROGNAME}$PROGSUFFIX", run, title="Run PocketOS", always_build=True)
