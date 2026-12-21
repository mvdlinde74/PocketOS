#!/usr/bin/env python3
"""Bounded cold-boot acceptance against the independently reviewed PocketOS SPARK oracles."""
import hashlib
import pathlib
import shutil
import subprocess
import sys
import tempfile
import time

BOOTS = 32
# Reviewed historical Linux-filter hero; provenance in target README.
RAW = "47d03472fab6bdaea7d6c823a40c00444ff34f82424a711bc3c3c3e4f3c75bc7"
PPM = "1440e9e2750fa03745dd296fc6bdc37d9dbdaa72132064f563c1820a06ecfc02"


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(exe, work, mode, marker):
    for name in ("frame.rgb565", "screenshot.ppm"):
        (work / name).unlink(missing_ok=True)
    result = subprocess.run([str(exe), mode], cwd=work, capture_output=True,
                            text=True, timeout=10, check=True)
    require(marker in result.stdout, result.stdout + result.stderr)


def check_frame(work):
    raw, ppm = work / "frame.rgb565", work / "screenshot.ppm"
    require(raw.stat().st_size == 768000, "Wrong RGB565 byte count")
    require(digest(raw) == RAW, "RGB565 regression")
    require(digest(ppm) == PPM, "PPM regression")


def main():
    exe, source = (pathlib.Path(x).resolve(strict=True) for x in sys.argv[1:])
    start = time.monotonic()
    with tempfile.TemporaryDirectory(prefix="pocketos-flame-") as temp:
        work = pathlib.Path(temp)
        storage = work / "storage.bin"
        shutil.copyfile(source, storage)
        pristine = storage.read_bytes()
        require(len(pristine) == 1048576, "Wrong ATUM storage size")
        for _ in range(BOOTS):
            # No kernel.img or installer in this directory; boot stored bytes.
            run(exe, work, "--boot-only", "cold boot PASS | 0x1337")
            check_frame(work)
            require(storage.read_bytes() == pristine, "Boot modified storage")
        print(f"Cold boots: {BOOTS}/{BOOTS} | raw + PPM exact | storage unchanged", flush=True)

        for offset, mask in ((0, 1), (4, 1), (6, 1), (8, 2), (12, 1), (16, 1), (20, 1)):
            damaged = bytearray(pristine)
            damaged[offset] ^= mask
            storage.write_bytes(damaged)
            run(exe, work, "--reject-only", "rejected image before PocketOS entry")
            require(not (work / "frame.rgb565").exists() and
                    not (work / "screenshot.ppm").exists(), "Rejected boot rendered a frame")
            require(storage.read_bytes() == damaged, "Rejected boot modified storage")
        print("Invalid images: 7/7 rejected before entry (including in-range entry offset)", flush=True)
        storage.write_bytes(pristine)
        run(exe, work, "--boot-only", "cold boot PASS | 0x1337")
        check_frame(work)
        require(storage.read_bytes() == pristine, "Recovery modified storage")
        print("Recovery: PASS | exact frame", flush=True)
    print(f"ATUM -> PocketOS FLAME PASS | {time.monotonic() - start:.3f}s host wall time")


if __name__ == "__main__":
    main()
