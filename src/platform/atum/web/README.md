# ATUM → RAITH → PocketOS: FOUNTAIN

Run `sh build.sh atum web` or `sh src/platform/atum/web/build.sh`.
Requires Clang with wasm32/wasm-ld, Python 3, Node.js, Git, and standard
shell tools. Dependencies are pinned to exact source revisions and checked
against the eight Git blob hashes in the build. A local dependency tree can
be provided through WEB_DEPS_DIR; WEB_BUILD_DIR overrides output location.
Default output: src/platform/atum/build/web/fountain.html. Open in a
WASM-capable browser and click IGNITE. Pause, resume, and reboot are supported.

The three modules are independently compiled:
- ATUM: exact upstream WASM BURNER implementation.
- RAITH: upstream independent web kernel with only 800x480 target dimensions
  substituted (not the installed Crown Micro GPU).
- PocketOS: original Core, Silk, resource atlas and C++ FOUNTAIN application,
  with the original archive's CRT-free runtime restored. No Core edits.
  Profile: VIDEO, THEME, LAUNCHER, FOUNTAIN, HELLO. No network or input driver.

ATUM validates and boots two separate BOOT v1 WASM images in bounded 1 MiB RAM
storage. RAITH starts first; then ATUM starts PocketOS. RAITH's render callback
drives the PocketOS frame and transfers native RGB565 words to RAITH's real
Framebuffer implementation, which converts to big-endian Display bytes.
Canvas converts those bytes only for presentation. PocketOS advances through
Silk and the original console command launches FOUNTAIN; no JS particles or
replacement fonts. Original graphics are still drawn by PocketOS, not RASTA
or KEHMRA. Those engines are not linked to this minimal RAITH web kernel.
This is a demo profile, not a fully interactive OS. Storage is RAM-only;
the installed ATUM/RAITH IndexedDB runtime and cross-chat persistence are
not used or changed. No public network or external browser dependencies.

## Evidence (local, 2026-12-13)

Node 22 test, two new WASM instances per module, deterministic 16 ms ticks:
```
ATUM -> RAITH -> PocketOS FOUNTAIN PASS | 1252 frames | 39 distinct FOUNTAIN hashes | all 384000 pixels/frame exact | two cold instances | CRC rejection per module
```
480,768,000 pixel comparisons, zero mismatches; 39 distinct sampled FOUNTAIN
frames, sampled hashes matched in order across two independent runs.
This is a transport/presentation equality test, not a new native-vs-WASM
golden-image certification. Both module payload corruption tests precede
normal boot and must not invoke the kernel.

The generated standalone HTML content was loaded in local headless Chromium:
IGNITE, moving FOUNTAIN, PAUSE, RESUME and REBOOT passed; no network requests
or JS errors. One observed host report was 60.0 FPS (not necessarily distinct
Core frames). Direct file:// navigation was blocked by the test browser policy;
the exact HTML content was tested using the supported document-content API.
No claim of iPad, in-chat execution, or fresh-checkout CI acceptance yet.
Local build used the original archive-backed baseline and exact upstream
dependency blobs; not a new GitHub checkout. No generated binaries committed.

Protect the pixels.
