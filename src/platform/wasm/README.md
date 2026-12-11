# PocketOS RC1 WASM spark POC

This is an additive adapter, not a reconstruction of PocketOS. It targets the exact project archive `PocketOS_V1.1_RC1.zip` (SHA-256 `34dd87daac107ba950442b1ad41ddcc9da6b2f3d5df4a19e7791ca31db1911b2`). The original RC1 Core, apps, Silk, PocketGUI and runtime are unchanged. This older RC1 archive is not the final GitLab snapshot identified in the root README. The source archive is not bundled here.

## Rebuild

Extract the verified RC1 archive into a separate directory and copy this `src/platform/wasm` directory into its source tree. Run `sh src/platform/wasm/build.sh`, `node src/platform/wasm/smoke.cjs`, then `python3 src/platform/wasm/pack.py`. Requires clang++ with wasm32 and wasm-ld, Node.js, Python 3; no Emscripten or WASI. The build intentionally excludes the hosted performance app. The standalone HTML uses exact ATUM Stage 0 bytes, checks SHA-256 and zero imports, and runs PocketOS only on explicit click. It is not a storage installation or a substitute renderer. There are no network calls.

## Observed locally (Node)

- Original RC1 archive hash matches supplied checksum.
- 132742-byte PocketOS WASM, zero imports, boot result 4919 (0x1337).
- 368x448 RGB565, real boot and launcher frames differ.
- `version`, `app list`, touch HELLO and `app launch HELLO` pass.
- `app launch REPL`, `gfx crown 50 80 2` pass and change framebuffer.
- ATUM stage 0 and browser launcher are separately exercised in the host; in-chat/iPad acceptance is still pending. No audio, storage, network, persistent boot, or cross-turn state is claimed.

The compiled payload and standalone launcher are in `demo/`. The private repository remains private. No CI is configured for this source-overlay POC.
