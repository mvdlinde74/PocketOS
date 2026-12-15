"""Native Windows hosted acceptance; all writes are in a disposable directory."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from verify_host_screenshot import verify

def main():
    exe=Path(sys.argv[1]).resolve(strict=True)
    env=dict(os.environ,SDL_VIDEO_DRIVER="dummy",SDL_AUDIO_DRIVER="dummy")
    def call(*args, expected=0, cwd):
        result=subprocess.run([str(exe),*args],cwd=cwd,env=env,stdin=subprocess.DEVNULL,timeout=240)
        if result.returncode!=expected:
            raise RuntimeError(f"{args}: expected {expected}, got {result.returncode}")
    subprocess.check_call([sys.executable,str(Path(__file__).with_name("test_ppm_to_p565.py"))])
    subprocess.check_call([sys.executable,str(Path(__file__).with_name("hosted_resource_import.py")),str(exe)])
    with tempfile.TemporaryDirectory(prefix="pocketos-windows-") as work:
        root=Path(work)
        call("--install",cwd=root)
        boot=root/"raith-boot.bin"
        trusted=boot.read_bytes()
        for mode in ("--smoke","--smoke-restart"):
            call(mode,cwd=root)
            if boot.read_bytes()!=trusted or not (root/"pocketos-files.rfs").stat().st_size:
                raise RuntimeError("boot/persistence invariant")
            verify(root)
            if mode=="--smoke-restart":
                for name in ("launcher.ppm","fountain.ppm","hello.ppm","spectacle.ppm",
                             "riddim-pattern.ppm","riddim-mixer.ppm","resource-preview.ppm","screenshot-reference.ppm"):
                    shutil.copy2(root/name,exe.parent/name)
                shutil.copy2(root/"screenshots/screenshot-000001.png",exe.parent/"screenshot.png")
            shutil.rmtree(root/"screenshots")
        corrupt=bytearray(trusted)
        corrupt[12]=255
        boot.write_bytes(corrupt)
        call("--smoke",expected=5,cwd=root)
        print("ATUM corrupt image: explicit rejection PASS")

if __name__=="__main__":
    main()
