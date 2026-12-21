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
one blit, exact RGB565 byte count, independent raw and PPM golden SHA-256.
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

### 2026-12-21 shared-filter golden review (800×480)

The 2050 ms SPARK capture now uses the same RGB565 wordmark filter as the
other targets. The original source artwork, scale, placement, background,
status rail and timeline are unchanged. The earlier hashes above are kept
as historical evidence of the original unfiltered rendering.

An independent expected frame was obtained from the pre-rendering main
commit `eeb4d42066c8494b527ed196bd6db21dd613c7a7` using the pinned ATUM loader
in `build.sh`. The baseline unmodified build first reproduced both historical
hashes. In a separate temporary checkout, only the old `#if defined(POCKETOS_RAITH_LINUX)`
guard inside `draw_logo_slice` in `src/core/boot.cpp` was changed to `#if 1`.
No other code, asset, target setting or compiler flag was changed. That
historical Linux algorithm, not the new renderer under test, produced the
new exact expected hashes:

- Raw RGB565: `47d03472fab6bdaea7d6c823a40c00444ff34f82424a711bc3c3c3e4f3c75bc7`
- PPM RGB888: `1440e9e2750fa03745dd296fc6bdc37d9dbdaa72132064f563c1820a06ecfc02`

Local Linux x86_64 `g++ -O2` comparison: candidate and independent historical
filter frames are byte-identical in both formats (768000 raw bytes).
Baseline versus filtered frame: 11,741 of 384,000 pixels differ, all inside
x=80..719, y=168..311 inclusive (the original logo rectangle); zero pixels
outside it differ. Visual review confirms the same mark and wordmark with
smoother edges. Both builds report 98 blits. The full-frame hashes are
integration oracles; the small independent RGB565 coverage fixtures in
`tests/foundation/boot_wordmark_cases.h` remain separate unit oracles.
Neither the test's capture time, dimensions, 32 cold boots, corruption
rejections, nor storage-integrity/recovery assertions have been relaxed.

## FLAME — repeatable cold boot

    sh build.sh atum flame

Builds and installs the trusted SPARK image once, then starts 32 independent
native processes from the same persistent storage without kernel.img or
reinstallation. Every run checks both the reviewed raw RGB565 and PPM
SHA-256 and all 1 MiB of storage for mutation. Seven contract-invalid images
(magic, version, machine, length, out-of-bounds entry, CRC, payload) must be
rejected before the PocketOS callback, with no output frame or storage
mutation. Restore the original image and require an exact recovery frame.
Each process has a 10-second host timeout. Temporary negative-test storage
is discarded; original SPARK outputs remain intact.

Local evidence (same Linux x86_64 archive-backed build and pinned loader as
SPARK; not a fresh GitHub checkout):
```
Cold boots: 32/32 | raw + PPM exact | storage unchanged
Invalid images: 7/7 rejected before entry
Recovery: PASS | exact frame
ATUM -> PocketOS FLAME PASS | 0.966s host wall time
```

Open ATUM limitation discovered in an initial negative test: an in-range
but invalid native entry offset passed the loader's header/CRC validation
and caused SIGILL. The CRC protects payload bytes, not the whole header.
The seven negative cases above are specifically contract-invalid images,
not proof that arbitrary corrupt headers or untrusted native code are safe.
Use only trusted locally generated images. Header integrity and isolation
remain open before BURNER. No ATUM upstream or PocketOS Core changes here.

## BURNER — hosted interactive PocketOS

On Linux x86_64 with the SDL2 runtime installed:

    sh build.sh atum burner

The build installs the trusted ATUM v2 bootstrap only when its separate
persistent storage file is absent. Subsequent boots use that stored image.
The actual pinned ATUM loader hands off to the host-linked original PocketOS
Core and shared SDL platform at 800x480 RGB565. The event loop continues
until the device window closes; the original CONSOLE window is available.
Use Esc/Q in the device window to exit. To restart without compiling:

    cd src/platform/atum/build/burner
    ./PocketOS-BURNER

Use `./PocketOS-BURNER --install` explicitly to repair the trusted bootstrap.
The complete 22-byte image is checked before invoking the loader, including
the header entry-offset that failed FLAME's exploratory corruption test.
This is a fixed-image guard, not a general ATUM header-integrity fix, and
assumes exclusive trusted local storage. No arbitrary downloaded code.

The BURNER profile uses 26 desktop applications (including System); network and
automatic orientation services and their dependent apps are disabled.
It reuses the SDL adapter with configurable native dimensions. Default
desktop dimensions stay 368x448. No Core, graphics, font or Silk changes.

    sh build.sh atum burner-test

Bounded local acceptance uses SDL dummy video/audio drivers and independent
processes. The actual original CONSOLE parser launches HELLO and returns to
LAUNCHER after the boot animation. It checks all frame sizes, differing
HELLO pixels, the unchanged persistent storage, missing-image rejection,
entry-offset and payload corruption rejection, and explicit recovery.
This does not test physical mouse, touch, speakers, every app, or long-run
stability. No real network/Radio TX. The full OS is host-linked, not a
self-contained relocatable ATUM kernel; browser and embedded targets remain open.

Local evidence on Linux x86_64 from the archive-backed source build and
pinned ATUM loader:
```
BURNER cold starts: 2/2 | launcher / HELLO / launcher | 25 apps
Header and payload corruption: 2/2 rejected | recovery PASS
PocketOS BURNER acceptance PASS
```
SPARK and FLAME rerun: original golden PPM exact, 32/32 cold boots,
7/7 contract-invalid images rejected and recovery PASS. Fresh GitHub
checkout and CI remain to be qualified.

## P0 migration — native header integrity

Native targets now pin ATUM 235cc76ee0e51faa3487a875a4f2c26d9e31c93a.
BOOT v4 covers the first 16 header bytes and the payload with CRC32; the
entry ABI and offset are checked by the upstream loader itself. The FLAME
negative suite includes an in-range entry-offset mutation. The fixed-image
BURNER guard remains defense in depth. Old v2 BURNER storage is deliberately
not bootable with the new loader: run the newly built PocketOS-BURNER
with --install explicitly to replace its own trusted bootstrap. The build
uses a revision-specific dependency directory to avoid stale cached ATUM
sources. The offline WASM target still uses its pinned WASM v1 ABI.
CRC is not authentication; use trusted images and exclusive storage.

The GitHub Actions workflow runs desktop compilation, native FLAME (which
includes SPARK), native BURNER smoke acceptance, and the full WASM FOUNTAIN
pixel test on independent clean checkouts. Actual workflow status is the
authority; these instructions do not imply a green CI result.
