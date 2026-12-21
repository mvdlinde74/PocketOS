#!/usr/bin/env python3
"""Bounded SDL BURNER acceptance; no display, audio device or network required."""
import os
import pathlib
import subprocess
import sys
import tempfile


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    exe = pathlib.Path(sys.argv[1]).resolve(strict=True)
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    with tempfile.TemporaryDirectory(prefix="pocketos-burner-") as temp:
        work = pathlib.Path(temp)
        storage = work / "burner-storage.bin"

        def run(*args, expected=0):
            result = subprocess.run([str(exe), *args], cwd=work, env=env,
                                    capture_output=True, text=True, timeout=15)
            require(result.returncode == expected, result.stdout + result.stderr)
            return result.stdout + result.stderr

        require("storage absent" in run("--smoke", expected=2), "Missing-image guard")
        run("--install")
        pristine = storage.read_bytes()
        require(len(pristine) == 1048576, "Wrong persistent capacity")

        def smoke():
            for name in ("launcher", "hello", "returned"):
                (work / (name + ".ppm")).unlink(missing_ok=True)
            log = run("--smoke")
            require("Silk -> LAUNCHER -> HELLO -> LAUNCHER | 27 apps | 800x480 RGB565" in log,
                    "Runtime navigation failed:\n" + log)
            require("BURNER PASS | 0x1337" in log, "Boot did not return successfully")
            frames = [(work / (name + ".ppm")).read_bytes()
                      for name in ("launcher", "hello", "returned")]
            for frame in frames:
                require(frame.startswith(b"P6\n800 480\n255\n") and len(frame) == 1152015,
                        "Incorrect frame geometry")
            require(frames[0] != frames[1], "HELLO did not change the framebuffer")
            require(storage.read_bytes() == pristine, "Boot changed persistent storage")

        smoke()
        smoke()
        print("BURNER cold starts: 2/2 | launcher / HELLO / launcher | 27 apps", flush=True)
        for offset in (12, 20):
            damaged = bytearray(pristine)
            damaged[offset] ^= 1
            storage.write_bytes(damaged)
            require("trusted image mismatch" in run("--smoke", expected=6), "Image guard failed")
            require(storage.read_bytes() == damaged, "Rejected boot changed storage")
        run("--install")
        smoke()
        print("Header and payload corruption: 2/2 rejected | recovery PASS", flush=True)
    print("PocketOS BURNER acceptance PASS")


if __name__ == "__main__":
    main()
