# ATUM / PocketOS SPARK — 800x480 RGB565

Run from the root on Linux x86_64 with clang++, git, Python 3 and coreutils:

    sh build.sh atum

Or: sh src/platform/atum/build.sh. ATUM is pinned to commit
4892f7fa0c927e933148eaf86b6be623a5d367bf. First run clones ATUM into
the ignored build directory; ATUM_DIR may point to a local copy whose three
loader source blobs must match the pinned hashes. No SDL or external graphics
engine is required.

The host owns the original C++ Core and a 768000-byte RGB565 framebuffer.
The actual ATUM POSIX BURNER validates, maps and executes a trusted two-byte
x86-64 BOOT v2 trampoline. It tail-calls the host's context entry, which
initializes PocketOS and runs the unmodified Silk boot sequence to the
original deterministic hero-frame capture time (2050 simulated ms).
This is a bootstrap integration SPARK, not a standalone relocated OS kernel,
interactive device, or browser target. No public network TX.

Acceptance: storage write/read across reopening, CRC corruption rejection
without invoking PocketOS, one successful entry returning 0x1337, at least
one blit, exact RGB565 byte count, original independent PPM golden SHA-256.
Artifacts under src/platform/atum/build: kernel.img, frame.rgb565 (LE),
screenshot.ppm (RGB888 preview), storage.bin, PocketOS-ATUM.

Local evidence on Linux x86_64, Clang 17 -O2, 2026-12-13:
```
PocketOS Core: 98 blits, 768000 RGB565 bytes
ATUM -> PocketOS SPARK PASS | 0x1337 | 800x480 RGB565
screenshot.ppm: OK
Golden image: PASS
```
PPM SHA-256: 52223a10b571d166357a29513dc833dd0cbf476f6881238ccd7a0f578036fe0b
Raw SHA-256: 9624b55d659d9892a4ab8534e0a39ddfab2c66b4fc7a5ad60c34b92356b9aed6

The local build used the original source archive with a matching manifest of
110 non-platform source blobs against main, excluding the two NETWORK files
whose only differences were whitespace/comments. The three ATUM source
blobs matched upstream exactly. Fresh clone and CI are not yet qualified.
Protect the pixels.
